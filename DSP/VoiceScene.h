#pragma once
#include "Spatial.h"
#include "Simd.h"

namespace parallax
{
    // Grandezze normalizzate. Solo campioni già ricevuti, nessun lookahead.
    struct Expression
    {
        float level = 0, pitch = 0, brightness = 0, rhythm = 0;
    };

    class VoiceFollower
    {
    public:
        void prepare(double rate) noexcept
        {
            fs = float(rate);
            pole = float(-std::expm1(-6.283185307 * 450 / rate));
            slow = float(-std::expm1(-1.0 / (0.080 * rate)));
            fast = float(-std::expm1(-1.0 / (0.006 * rate)));
            reset();
        }

        void reset() noexcept
        {
            value = {};
            low = envelope = average = high = pitch = pulse = 0;
            age = lastBeat = 0;
            armed = false;
        }

        void push(float x) noexcept
        {
            const float magnitude = std::abs(x);
            envelope += fast * (magnitude - envelope);
            average += slow * (envelope - average);
            low += pole * (x - low);
            high += fast * (std::abs(x - low) - high);
            // Periodo della componente bassa con isteresi. Congela la stima
            // sulle fricative invece di interpretarle come note molto alte.
            age = std::min(age + 1, int(fs));
            if (low < -0.3f * envelope) armed = true;
            if (armed && low > 0.3f * envelope)
            {
                if (envelope > 0.001f && age > fs / 500 && age < fs / 65)
                    pitch = std::clamp((fs / float(age) - 170) / 160, -1.0f, 1.0f);
                age = 0;
                armed = false;
            }
            if (age > fs * 0.04f) pitch = 0;
            lastBeat = std::min(lastBeat + 1, int(fs));
            if (envelope > 1.6f * average + 0.002f && lastBeat > fs * 0.09f)
            {
                pulse = std::min(1.0f, fs * 0.18f / float(lastBeat));
                lastBeat = 0;
            }
            pulse -= 0.3f * slow * pulse;
        }

        Expression read(float step) noexcept
        {
            const float k = std::min(1.0f, slow * step * 2);
            const float activity = std::clamp((envelope - 0.0007f) * 250, 0.0f, 1.0f);
            value.level += k * (std::min(1.0f, 3 * std::sqrt(envelope)) * activity - value.level);
            value.brightness += k * (activity * std::clamp(1.8f * high / (envelope + 1.e-5f) - 0.8f, -1.0f, 1.0f) - value.brightness);
            value.pitch += k * (pitch * activity - value.pitch);
            value.rhythm += k * (pulse * activity - value.rhythm);
            return value;
        }

    private:
        Expression value;
        float fs = 48000, pole = 0, slow = 0, fast = 0;
        float low = 0, envelope = 0, average = 0, high = 0, pitch = 0, pulse = 0;
        int age = 0, lastBeat = 0;
        bool armed = false;
    };

    // Le tre bande sono complementari. Si attenua soltanto il Side generato:
    // il parlato diretto e la sua somma mono rimangono intatti.
    class SmartGuard
    {
        struct Split
        {
            float lo = 0, hi = 0;
            std::array<float, 3> split(float x, float a, float b) noexcept
            {
                lo += a * (x - lo);
                hi += b * (x - hi);
                return { lo, hi - lo, x - hi };
            }
        };
        using Bands = std::array<float, 4>;
    public:
        void prepare(double rate) noexcept
        {
            a = float(-std::expm1(-6.283185307 * 180 / rate));
            b = float(-std::expm1(-6.283185307 * 4200 / rate));
            follow = float(-std::expm1(-1.0 / (0.006 * rate)));
            release = float(-std::expm1(-1.0 / (0.090 * rate)));
            attack = float(-std::expm1(-1.0 / (0.001 * rate)));
            reset();
        }

        void reset() noexcept
        {
            reference = {}; generated = {}; counter = 0;
            power = {}; spread = {};
            gain.fill(1);
            target.fill(1);
        }

        float process(float mid, float side, float amount) noexcept
        {
            const auto m = reference.split(mid, a, b);
            const auto s = generated.split(side, a, b);
            const float previousCentre = power[1];
           #if PARALLAX_HAS_SSE2
            const auto update = [this](Bands& levels, __m128 x)
            {
                const auto old = _mm_loadu_ps(levels.data());
                const auto delta = _mm_sub_ps(_mm_mul_ps(x, x), old);
                _mm_storeu_ps(levels.data(), _mm_add_ps(old, _mm_mul_ps(_mm_set1_ps(follow), delta)));
            };
            const auto sideBands = _mm_setr_ps(s[0], s[1], s[2], 0);
            update(power, _mm_setr_ps(m[0], m[1], m[2], 0));
            update(spread, sideBands);
           #else
            for (size_t i = 0; i < 3; ++i)
            {
                power[i] += follow * (m[i] * m[i] - power[i]);
                spread[i] += follow * (s[i] * s[i] - spread[i]);
            }
           #endif
            if (counter == 0)
            {
                for (size_t i = 0; i < 3; ++i)
                {
                    // L/R = M ± S. Quando S domina, la covarianza diventa negativa.
                    const float limit = power[i] * (i == 0 ? 0.20f : 0.85f);
                    const float ratio = limit / (spread[i] + 1.e-12f);
                    target[i] = ratio < 1 ? std::sqrt(ratio) : 1;
                }
                // Mantieni l'ordine della catena scalare per il confronto col centro.
                if (power[0] > 0.65f * previousCentre + 1.e-8f) target[0] *= 0.38f;
                if (power[2] > 0.65f * power[1] + 1.e-8f) target[2] *= 0.55f;
            }
            counter = (counter + 1) & 15;
           #if PARALLAX_HAS_SSE2
            const auto g = _mm_loadu_ps(gain.data()), t = _mm_loadu_ps(target.data());
            const auto down = _mm_cmplt_ps(t, g);
            const auto rate = _mm_or_ps(_mm_and_ps(down, _mm_set1_ps(attack)),
                                        _mm_andnot_ps(down, _mm_set1_ps(release)));
            const auto next = _mm_add_ps(g, _mm_mul_ps(rate, _mm_sub_ps(t, g)));
            _mm_storeu_ps(gain.data(), next);
            Bands out;
            _mm_storeu_ps(out.data(), _mm_mul_ps(sideBands, next));
            const float result = out[0] + out[1] + out[2];
           #else
            float result = 0;
            for (size_t i = 0; i < 3; ++i)
            {
                gain[i] += (target[i] < gain[i] ? attack : release) * (target[i] - gain[i]);
                result += s[i] * gain[i];
            }
           #endif
            return side + amount * (result - side);
        }
    private:
        Split reference, generated;
        Bands power {}, spread {}, gain {}, target {};
        float a = 0, b = 0, follow = 0, release = 0, attack = 0;
        int counter = 0;
    };

    inline VoicePoint scenePosition(const SceneControls& s, float turn, const Expression& e,
                                    const std::array<float, 8>& curve) noexcept
    {
        auto p = s.main;
        const float angle = 6.283185307f * turn;
        switch (s.path)
        {
            case 1: p.az += 360 * turn; break;
            case 2: p.az += 85 * std::sin(angle); p.el += 38 * std::sin(2 * angle); break;
            case 3:
                p.az += 720 * turn;
                p.el += 54 * std::sin(angle);
                p.distance *= 1 + 0.6f * std::cos(angle);
                break;
            case 4:
                p.az += 55 * std::sin(angle) + 27 * std::sin(3 * angle + 1);
                p.el += 32 * std::sin(2 * angle + 0.5f);
                p.distance *= 1 + 0.3f * std::sin(5 * angle);
                break;
            case 5:
            {
                const float index = 8 * turn;
                const int i = int(index);
                const auto x = curve[size_t(i & 7)], y = curve[size_t((i + 1) & 7)];
                p.az += 120 * (x + (y - x) * (index - float(i)));
                break;
            }
        }
        // Riduci i movimenti nei silenzi e sulle consonanti esplosive.
        const float amount = s.reactive;
        const float active = std::min(1.0f, 4 * e.level);
        const float home = s.main.az + amount * (active - 1) * s.main.az;
        p.az += home - s.main.az + amount * (80 * s.toneDrive * e.brightness
                  + 55 * s.levelDrive * e.level * std::sin(angle)) * (1 - 0.6f * e.rhythm);
        p.el += amount * 70 * s.pitchDrive * e.pitch;
        p.el = std::clamp(p.el, -89.0f, 89.0f);
        p.distance = std::clamp(p.distance * (1 + amount * (e.level - 0.5f)), 0.3f, 6.0f);
        return p;
    }

    class VoiceScene
    {
        // Si aggiorna la geometria a cadenza fissa indipendente dall'host.
        // Il filtro dei vettori evita salti sia tra i percorsi sia a ±180°.
        struct Source
        {
            Direction position {}, target {};
            float distance = 1, targetDistance = 1, low = 0, spin = 0, air = 0, targetAir = 0;
            float grain = 0, drift = 0, shifted = 0, delay = 0;
            float lastPitch = 100, lastAz = 10000, lastEl = 10000;
            FractionalTap earDelay;
            float tint = 0, nearGain = 1, farGain = 1, lowGain = 0, airGain = 0;
            bool stationary = false;

            void reset() noexcept
            {
                position = {};
                lastAz = lastEl = 10000;
                lastPitch = 100;
                spin = grain = low = drift = shifted = delay = 0;
                stationary = false;
            }

            void aim(VoicePoint p, bool first, float fs) noexcept
            {
                constexpr float rad = 0.01745329252f;
                if (p.az != lastAz || p.el != lastEl)
                {
                    lastAz = p.az;
                    lastEl = p.el;
                    const float h = std::cos(rad * p.el);
                    target = { h * std::cos(rad * p.az), h * std::sin(rad * p.az), std::sin(rad * p.el) };
                }
                targetDistance = p.distance;
                targetAir = p.distance / (1 + p.distance);
                if (first)
                {
                    position = target;
                    distance = targetDistance;
                    air = targetAir;
                    delay = p.delayMs * fs * 0.001f;
                }
            }

            // Una copia ferma mantiene i coefficienti fino al prossimo
            // movimento. Durante una transizione il filtro avanza per campione.
            void updateEar(float samples) noexcept
            {
                const float offset = std::abs(position.y);
                earDelay = samples * offset;
                nearGain = 1 + 0.42f * offset;
                farGain = 1 - 0.65f * offset;
                tint = 0.16f * position.z + 0.1f * position.x;
                lowGain = 1 - 0.85f * air;
                airGain = 1.45f - 1.05f * air;
            }

            void cacheEar(float samples) noexcept
            {
                stationary = position.x == target.x && position.y == target.y && position.z == target.z
                          && air == targetAir && distance == targetDistance;
                if (stationary) updateEar(samples);
            }

            void move(float slew) noexcept
            {
                position.x += slew * (target.x - position.x);
                position.y += slew * (target.y - position.y);
                position.z += slew * (target.z - position.z);
                distance += slew * (targetDistance - distance);
                air += slew * (targetAir - air);
            }

            float filter(float signal, float slew) noexcept
            {
                move(slew);
                low += (1 - 0.85f * air) * (signal - low);
                return low * (1.45f - 1.05f * air);
            }
        };
    public:
        void prepare(double rate)
        {
            fs = float(rate);
            slew = float(-std::expm1(-1.0 / (0.008 * rate)));
            window = fs * 0.035f;
            early = 0.0071f * fs;
            late = 0.0113f * fs;
            earSamples = 0.00065f * fs;
            primary.prepare(rate);
            reflections.prepare(rate);
            follower.prepare(rate);
            bass.prepare(rate);
            guard.prepare(rate);
            // Un solo anello per le tre copie, le dissolvenze e le riflessioni.
            size_t length = 2;
            while (length < rate * 0.46 + 4) length *= 2;
            ring.assign(length, 0);
            mask = length - 1;
            reset();
        }

        void reset() noexcept
        {
            active = true;
            stop();
            guard.reset();
            guarding = false;
        }

        float protect(float mid, float side, float amount) noexcept
        {
            if (amount > 0)
            {
                guarding = true;
                return guard.process(mid, side, amount);
            }
            if (guarding) { guard.reset(); guarding = false; }
            return side;
        }

        void stop() noexcept
        {
            if (! active) return;
            active = false;
            counter = cursor = valid = 0;
            phase = 0;
            expression = {};
            bass.reset();
            follower.reset();
            primary.reset();
            reflections.reset();
            following = playing = copying = false;
            for (auto& obj : sources) obj.reset();
        }

        const Direction& direction(size_t i) const noexcept { return sources[i].position; }
        float distance(size_t i) const noexcept { return sources[i].distance; }

        template<bool full = false>
        SpatialDelta process(float mid, const Controls& c, float mainWeight, float attack) noexcept
        {
            const auto& s = c.scene;
            if (full || s.reactive > 0) { follower.push(mid); following = true; }
            else if (following) { follower.reset(); expression = {}; following = false; }
            const float signal = bass.process(mid, c.bassMonoHz) * (1 - attack * c.transientPreserve);
            cursor = (cursor + 1) & mask;
            ring[cursor] = signal;
            if (valid <= mask) ++valid;
            const bool main = full || mainWeight > 0;
            const bool copies = full || s.objects > 0;
            if (counter == 0 || playing != main || copying != copies)
            {
                expression = full || s.reactive > 0 ? follower.read(interval) : Expression {};
                if (main)
                {
                    const auto p = scenePosition(s, phase, expression, c.curve);
                    sources[0].aim(p, ! playing, fs);
                    if (full || s.path || s.reactive > 0)
                        advance(phase, s.speed * (1 + s.reactive * s.pulseDrive * expression.rhythm));
                    else phase = 0;
                }
                else if (playing) { primary.reset(); sources[0].reset(); phase = 0; }
                if (! copies && copying)
                {
                    reflections.reset();
                    for (size_t i = 1; i < sources.size(); ++i) sources[i].reset();
                }
                for (size_t i = 0; copies && i < s.copies.size(); ++i)
                {
                    auto point = s.copies[i];
                    auto& obj = sources[i + 1];
                    if (point.spin == 0) obj.spin = 0;
                    point.az += obj.spin * 360;
                    obj.aim(point, ! copying, fs);
                    obj.cacheEar(earSamples);
                    advance(obj.spin, point.spin);
                    if (obj.lastPitch != point.semitones)
                    {
                        obj.lastPitch = point.semitones;
                        obj.drift = (1 - std::exp2(point.semitones / 12)) / window;
                    }
                }
                playing = main;
                copying = copies;
                active = true;
            }
            counter = (counter + 1) & (interval - 1);
            SpatialDelta result {};
            if (main)
            {
                auto& lead = sources[0];
                const float direct = s.doppler == 0 ? signal
                                   : signal + s.doppler * (tap(lead.distance * fs / 343) - signal);
                const float filtered = lead.filter(direct, slew);
                const auto cue = primary.process(filtered, lead.position, c.monoSafe);
                const float diffuse = s.size == 0 ? 0 : (tap(early) - tap(late)) * 0.25f;
                const float spread = s.size * (1.0f + s.reactive * s.levelDrive * expression.level);
                result.side = mainWeight * (cue.side * (0.6f + 0.5f * s.focus)
                              + spread * (1.2f - s.focus) * diffuse);
                result.mid = mainWeight * (1 - c.monoSafe) * (filtered + cue.mid - signal);
            }
            if (copies)
            {
                // Una sola storia interaurale a tre canali. Per le copie si
                // usa un modello ridotto di ritardo, ombra e altezza.
                EarHistory<3>::Frame voices;
                for (size_t i = 0; i < s.copies.size(); ++i)
                {
                    auto& obj = sources[i + 1];
                    const auto& p = s.copies[i];
                    const auto v = p.level > 0 ? transpose(obj, p) : 0;
                    if (! obj.stationary)
                    {
                        obj.move(slew);
                        obj.updateEar(earSamples);
                    }
                    obj.low += obj.lowGain * (v - obj.low);
                    voices[i] = p.level * (obj.low * obj.airGain + obj.tint * (v - obj.low));
                }
                reflections.push(voices);
                float common = 0, lateral = 0;
                for (size_t i = 0; i < voices.size(); ++i)
                {
                    const auto& obj = sources[i+1];
                    const float farEar = reflections.read(obj.earDelay, i) * obj.farGain;
                    const float nearEar = voices[i] * obj.nearGain;
                    lateral += obj.position.y < 0 ? farEar - nearEar : nearEar - farEar;
                    common += nearEar + farEar;
                }
                result.side += 0.25f * s.objects * lateral;
                result.mid += 0.25f * s.objects * (1 - 0.98f * c.monoSafe) * common;
            }
            return result;
        }

    private:
        void advance(float& turn, float speed) const noexcept
        {
            turn += speed * interval / fs;
            turn -= std::floor(turn);
        }

        float tap(FractionalTap delay) const noexcept
        {
            const size_t n = size_t(delay.whole);
            const size_t i = cursor - n;
            const float x = n < valid ? ring[i & mask] : 0;
            const float y = n + 1 < valid ? ring[(i - 1) & mask] : 0;
            return x + delay.fraction * (y - x);
        }

        float transpose(Source& obj, const VoicePoint& p) const noexcept
        {
            // Letture frazionarie sfalsate di mezza finestra con pesi complementari.
            const float targetDelay = p.delayMs * (0.001f * fs);
            if (obj.delay != targetDelay)
                obj.delay += std::clamp(targetDelay - obj.delay, -0.45f, 0.45f);
            if (p.semitones == 0 && obj.shifted == 0) return tap(obj.delay);
            obj.shifted += slew * (std::min(1.0f, 5 * std::abs(p.semitones)) - obj.shifted);
            if (obj.shifted < 0.0001f && p.semitones == 0)
            {
                if (obj.shifted < 1.e-29f) obj.shifted = 0;
                return tap(obj.delay);
            }
            obj.grain += obj.drift;
            if (obj.grain >= 1) obj.grain -= 1;
            if (obj.grain < 0) obj.grain += 1;
            const float other = obj.grain < 0.5f ? obj.grain + 0.5f : obj.grain - 0.5f;
            const float a = tap(obj.delay + window * obj.grain);
            const float b = tap(obj.delay + window * other);
            const float blend = std::abs(2 * obj.grain - 1);
            const float shifted = a + blend * (b - a);
            return obj.shifted > 0.9999f ? shifted : obj.shifted * shifted + (1 - obj.shifted) * tap(obj.delay);
        }

        static constexpr int interval = 32;
        std::array<Source, 4> sources;
        Hrtf primary;
        EarHistory<3> reflections;
        VoiceFollower follower;
        Expression expression;
        SpatialBass bass;
        SmartGuard guard;
        std::vector<float> ring;
        size_t cursor = 0, valid = 0, mask = 0;
        FractionalTap early, late;
        float earSamples = 0;
        int counter = 0;
        float fs = 48000, phase = 0, window = 0, slew = 0;
        bool active = false, guarding = false;
        bool following = false, playing = false, copying = false;
    };
}
