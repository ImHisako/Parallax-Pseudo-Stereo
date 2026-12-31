#pragma once

#include "Controls.h"
#include "SideHighPass.h"
#include "Simd.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <vector>

namespace parallax
{
    // Assi AmbiX: davanti, sinistra, alto. Angoli in gradi nel pannello.
    struct Direction { float x, y, z; };
    struct Ambisonic
    {
        float w, y, z, x; // ACN 0–3, normalizzazione SN3D

        static Ambisonic encode(float input, Direction d) noexcept
        {
            return { input, input * d.y, input * d.z, input * d.x };
        }
    };

    class Trajectory
    {
    public:
        void prepare(double rate) noexcept { period = 1.0 / rate; reset(); }
        void reset() noexcept { phase = 0; cell = -1; }

        static Direction position(const Controls& c, float turns) noexcept
        {
            constexpr float rad = 0.01745329252f;
            const float angle = turns * 6.28318530718f;
            const float az = rad * c.azimuthDeg;
            const float el = rad * std::clamp(c.elevationDeg
                + 80.0f * c.vertical * c.depth * std::sin(2 * angle), -90.0f, 90.0f);
            const float horizontal = std::cos(el);
            if (c.orbit >= 1)
                return { horizontal * std::cos(az + angle), horizontal * std::sin(az + angle), std::sin(el) };
            const float x = std::cos(az), y = std::sin(az);
            // Interpolare i vettori, non l'angolo del giro al passaggio per 360°.
            const float dx = x + c.orbit * (std::cos(az + angle) - x);
            const float dy = y + c.orbit * (std::sin(az + angle) - y);
            return { horizontal * dx, horizontal * dy, std::sin(el) };
        }

        float turns() const noexcept { return float(phase); }
        void advance(const Controls& c) noexcept
        {
            if (c.orbit > 0)
            {
                phase += period * c.rateHz * (1 - 2 * c.panReverse);
                if (phase >= 1.0) phase -= 1.0;
                else if (phase < 0.0) phase += 1.0;
            }
            else phase = 0;
        }

        Direction next(const Controls& c) noexcept
        {
            // Griglia angolare, indipendente dai blocchi e dalla velocità.
            // Si calcolano solo i due estremi del tratto in uso. I cambi di
            // parametri invalidano subito il tratto, anche durante una rampa.
            constexpr int divisions = 8192;
            const float amplitude = c.vertical * c.depth;
            if ((c.orbit != 0 && c.orbit != 1) || std::abs(c.elevationDeg) + 80 * amplitude > 90)
            {
                cell = -1;
                const auto d = position(c, turns());
                advance(c);
                return d;
            }
            const float coordinate = c.orbit == 0 ? 0 : turns() * divisions;
            const int index = int(coordinate);
            if (index != cell || azimuth != c.azimuthDeg || elevation != c.elevationDeg
                || excursion != amplitude || orbit != c.orbit)
            {
                cell = index;
                azimuth = c.azimuthDeg;
                elevation = c.elevationDeg;
                excursion = amplitude;
                orbit = c.orbit;
                cached = position(c, float(index) / divisions);
                const auto end = position(c, float(index + 1) / divisions);
                slope = { end.x - cached.x, end.y - cached.y, end.z - cached.z };
            }
            advance(c);
            const float t = coordinate - float(index);
            return { cached.x + t * slope.x, cached.y + t * slope.y, cached.z + t * slope.z };
        }

    private:
        double phase = 0, period = 0;
        Direction cached {}, slope {};
        int cell = -1;
        float azimuth = 0, elevation = 0, excursion = 0, orbit = 0;
    };

    inline float spatialInput(float x) noexcept
    {
        return std::isfinite(x) && std::abs(x) >= std::numeric_limits<float>::min()
            ? std::clamp(x, -0x1p32f, 0x1p32f) : 0;
    }

    // Filtra direttamente il ramo direzionale, anche quando le alte
    // mantengono aperta la sonda. La sonda non ruota la fase dell'audio.
    class SpatialBass
    {
    public:
        void prepare(double rate) noexcept
        {
            radians = float(6.283185307179586 / rate);
            follow = float(-std::expm1(-1.0 / (0.030 * rate)));
            reset();
        }

        void reset() noexcept
        {
            low = total = upper = previousHz = 0;
            filter = probe = {};
        }

        float process(float input, float hz) noexcept
        {
            if (hz != previousHz)
            {
                previousHz = hz;
                const float k = radians * hz * 0.33f;
                coefficient = k / (1 + k);
                filter.tune(radians * hz * pole, 1.0 / 1.45);
                probe.tune(radians * hz * 1.25, std::sqrt(2.0));
            }
            low += coefficient * (input - low);
            // Una coppia di zeri sotto il taglio contiene la rotazione di
            // fase nei medio-bassi rispetto al passa-alto di sesto ordine.
            constexpr double zero = 0.46 / pole;
            const float high = filter.process(input - low, zero * zero);
            const float detected = probe.process(input, 0);
            total += follow * (input * input - total);
            upper += follow * (detected * detected - upper);
            return high * std::min(1.0f, upper / (total + 1.e-16f));
        }

    private:
        static constexpr double pole = 0.70;
        struct Section
        {
            double band = 0, integrator = 0, a = 0, g = 0, damped = 0;
            void tune(double radians, double damping) noexcept
            {
                g = std::tan(0.5 * radians);
                damped = g + damping;
                a = 1.0 / (1 + g * damped);
            }
            float process(double input, double mixLow) noexcept
            {
                const double hp = (input - damped * band - integrator) * a;
                const double bp = band + g * hp;
                const double lp = integrator + g * bp;
                band = bp + g * hp;
                integrator = lp + g * bp;
                return float(hp + mixLow * lp);
            }
        } filter, probe;
        float radians = 0, follow = 0, low = 0, total = 0, upper = 0;
        float previousHz = 0, coefficient = 0;
    };

    // Bus FOA nativo. Il riferimento dry e di bypass è W, senza direzione.
    class AmbisonicEncoder
    {
    public:
        void prepare(double rate) noexcept
        {
            trajectory.prepare(rate);
            bass.prepare(rate);
            step = float(1.0 / (0.010 * rate));
            reset();
        }

        void reset() noexcept { trajectory.reset(); bass.reset(); bypass = 0; }
        float turns() const noexcept { return trajectory.turns(); }

        Ambisonic process(float source, const Controls& c, bool bypassed) noexcept
        {
            const auto position = trajectory.next(c);
            const float mid = spatialInput(source);
            // Una sorgente ferma mantiene i coefficienti esatti anche in DC.
            // Durante l'orbita i bassi rimangono nel solo canale omnidirezionale.
            const float high = bass.process(mid, c.bassMonoHz);
            const float directional = (1 - c.orbit) * mid + c.orbit * high;
            bypass = std::clamp(bypass + (bypassed ? step : -step), 0.0f, 1.0f);
            const float gain = (1 - bypass) * c.gain + bypass;
            const float w = mid * gain;
            const float level = directional * c.gain * c.mix * (1 - bypass);
            const float trim = 1 / std::max({ 1.0f, std::abs(w), std::abs(level) });
            auto field = Ambisonic::encode(level * trim, position);
            field.w = w * trim;
            return field;
        }

    private:
        Trajectory trajectory;
        SpatialBass bass;
        float step = 0, bypass = 0;
    };

    // Differenze rispetto al percorso diretto. Il Mid non entra nel ritardo.
    struct SpatialDelta { float mid = 0, side = 0; };

    struct FractionalTap
    {
        // Ritardi positivi e limitati dalle linee in prepare(). La conversione
        // signed a 32 bit evita il percorso generico float -> uint64 su x64.
        FractionalTap(float delay = 0) noexcept : whole(int(delay)), fraction(delay - float(whole)) {}
        int whole;
        float fraction;
    };

    template <size_t channels>
    class EarHistory
    {
    public:
        using Frame = std::array<float, channels>;

        void prepare(double rate)
        {
            size_t length = 2;
            while (length < rate * 0.001 + 2) length *= 2;
            data.resize(length + (channels == maxCopies ? 1 : 0));
            mask = length - 1;
            reset();
        }

        void reset() noexcept { cursor = valid = 0; }

        void push(Frame frame) noexcept
        {
            cursor = (cursor + 1) & mask;
            data[cursor] = frame;
            if constexpr (channels == maxCopies)
                if (cursor == 0) data[mask + 1] = frame;
            if (valid <= mask) ++valid;
        }

        float read(FractionalTap tap, size_t channel = 0) const noexcept
        {
            const auto n = size_t(tap.whole);
            const auto i = cursor - n;
            const float a = n < valid ? data[i & mask][channel] : 0;
            const float b = n + 1 < valid ? data[(i - 1) & mask][channel] : 0;
            return a + tap.fraction * (b - a);
        }

       #if PARALLAX_HAS_SSE2
        // Solo una riduzione modulo per canale. La sentinella in fondo
        // all'anello rende contigui i due campioni anche al cambio di giro.
        __m128 readFour(__m128 delay, size_t first) const noexcept
        {
            static_assert(channels == maxCopies);
            if (valid <= mask)
            {
                alignas(16) float d[4];
                _mm_store_ps(d, delay);
                return _mm_setr_ps(read(d[0], first), read(d[1], first+1),
                                   read(d[2], first+2), read(d[3], first+3));
            }
            const auto whole = _mm_cvttps_epi32(delay);
            const auto fraction = _mm_sub_ps(delay, _mm_cvtepi32_ps(whole));
            const auto previous = _mm_sub_epi32(_mm_set1_epi32(int(cursor)-1), whole);
            alignas(16) int pos[4];
            _mm_store_si128(reinterpret_cast<__m128i*>(pos), _mm_and_si128(previous, _mm_set1_epi32(int(mask))));
            const auto gather = [&](size_t i)
            {
                const auto* p = data.data() + i;
                return _mm_setr_ps(p[pos[0]][first], p[pos[1]][first+1],
                                   p[pos[2]][first+2], p[pos[3]][first+3]);
            };
            const auto a = gather(1), b = gather(0);
            return _mm_add_ps(a, _mm_mul_ps(fraction, _mm_sub_ps(b, a)));
        }
       #endif

    private:
        std::vector<Frame> data;
        size_t cursor = 0, valid = 0, mask = 0;
    };

    struct Pinna
    {
        Pinna() = default;
        Pinna(float samplesPerMs, Direction d) noexcept
        {
            const float rear = 0.5f * (1 - d.x);
            delay = samplesPerMs * (0.075f - 0.025f * d.z + 0.015f * rear);
            reflection = 0.16f + 0.07f * rear;
        }

        float delay = 0, reflection = 0;
    };

    class Hrtf
    {
    public:
        void prepare(double rate)
        {
            samplesPerMs = float(rate * 0.001);
            pole = float(-std::expm1(-6.283185307179586 * 1600.0 / rate));
            history.prepare(rate);
            reset();
        }

        void reset() noexcept { history.reset(); low = 0; }

        SpatialDelta process(float sample, Direction d, float monoSafe) noexcept
        {
            // HRTF parametrica. Riflessione precoce del padiglione, più
            // breve in alto. Il contributo posteriore attenua gli acuti.
            history.push({ sample });
            const Pinna pinna(samplesPerMs, d);
            const float colour = pinna.reflection * (history.read(pinna.delay) - sample);
            const float lateral = std::abs(d.y);
            if (lateral == 0)
            {
                low += pole * (sample + colour - low);
                return { (1 - 0.9f * monoSafe) * colour, 0 };
            }
            // Solo l'orecchio lontano riceve il ritardo interaurale (0–650 µs).
            const float delay = samplesPerMs * lateral * (0.52f + 0.13f * lateral * lateral);
            const float delayed = history.read(delay);
            const float farInput = delayed + pinna.reflection * (history.read(delay + pinna.delay) - delayed);
            low += pole * (farInput - low);
            const float nearEar = (sample + colour) * (1 + 0.20f * lateral);
            const float farEar = (farInput + 0.72f * lateral * (low - farInput)) * (1 - 0.20f * lateral);

            // Mono Safe rimuove il pettine dell'ITD dalla somma. Resta un
            // indizio spettrale comune limitato anche sul piano mediano.
            const float common = 0.5f * (nearEar + farEar) - sample;
            const float side = 0.5f * (nearEar - farEar);
            return { (1 - monoSafe) * common + monoSafe * 0.10f * colour,
                     d.y < 0 ? -side : side };
        }

    private:
        EarHistory<1> history;
        float low = 0, pole = 0, samplesPerMs = 0;
    };

    class AmbisonicDecoder
    {
    public:
        void prepare(double rate)
        {
            history.prepare(rate);
            constexpr Direction axes[] { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
            for (size_t i = 0; i < taps.size(); ++i)
            {
                const Pinna pinna(float(rate * 0.001), axes[i]);
                taps[i] = pinna.delay;
                weights[i] = pinna.reflection;
            }
            for (auto& ear : lateral) ear.prepare(rate);
        }

        void reset() noexcept
        {
            history.reset();
            for (auto& ear : lateral) ear.reset();
        }

        SpatialDelta process(Ambisonic a, float monoSafe) noexcept
        {
            // Decodifica di base su un ottaedro. I sei segnali si sommano
            // a W. Le differenze di ciascuna coppia ricostruiscono X,Y,Z.
            const float w = a.w / 6.0f;
            const auto left = lateral[0].process(w + 0.5f * a.y, { 0, 1, 0 }, monoSafe);
            const auto right = lateral[1].process(w - 0.5f * a.y, { 0, -1, 0 }, monoSafe);

            // Sui quattro assi mediani le orecchie coincidono: basta la
            // riflessione del padiglione, con ritardi costanti e un solo anello.
            const EarHistory<4>::Frame signals { w + 0.5f * a.x, w - 0.5f * a.x,
                                                 w + 0.5f * a.z, w - 0.5f * a.z };
            history.push(signals);
            float colour = 0;
            for (size_t i = 0; i < taps.size(); ++i)
                colour += weights[i] * (history.read(taps[i], i) - signals[i]);
            return { left.mid + right.mid + (1 - 0.9f * monoSafe) * colour, left.side + right.side };
        }

    private:
        EarHistory<4> history;
        std::array<FractionalTap, 4> taps {};
        std::array<float, 4> weights {};
        std::array<Hrtf, 2> lateral;
    };

    class SpatialRenderer
    {
    public:
        void prepare(double rate)
        {
            trajectory.prepare(rate);
            direct.prepare(rate);
            decoder.prepare(rate);
            for (auto& filter : bass) filter.prepare(rate);
            active = decoding = false;
        }

        void clearAudio() noexcept
        {
            if (! active) return;
            for (auto& filter : bass) filter.reset();
            direct.reset();
            decoder.reset();
            active = decoding = false;
        }

        void reset() noexcept { clearAudio(); trajectory.reset(); }
        float turns() const noexcept { return trajectory.turns(); }
        void advance(const Controls& c) noexcept { trajectory.advance(c); }

        SpatialDelta process(float mid, const Controls& c, float transient, const Ambisonic* input) noexcept
        {
            active = true;
            const float preserve = 1 - c.transientPreserve * transient;
            const auto filter = [&](size_t i, float sample)
            {
                return bass[i].process(sample, c.bassMonoHz) * preserve;
            };
            const float signal = filter(0, mid);
            if (input)
                return decoder.process({ signal, filter(1, spatialInput(input->y)),
                                         filter(2, spatialInput(input->z)),
                                         filter(3, spatialInput(input->x)) }, c.monoSafe);

            const auto position = trajectory.next(c);
            if (c.ambisonic >= 1)
            {
                if (directActive) direct.reset();
                directActive = false;
                decoding = true;
                return decoder.process(Ambisonic::encode(signal, position), c.monoSafe);
            }
            auto delta = direct.process(signal, position, c.monoSafe);
            directActive = true;
            if (c.ambisonic > 0)
            {
                const auto field = Ambisonic::encode(signal, position);
                const auto decoded = decoder.process(field, c.monoSafe);
                delta.mid += c.ambisonic * (decoded.mid - delta.mid);
                delta.side += c.ambisonic * (decoded.side - delta.side);
                decoding = true;
            }
            else if (decoding)
            {
                decoder.reset();
                decoding = false;
            }
            return delta;
        }

    private:
        std::array<SpatialBass, 4> bass;
        Trajectory trajectory;
        Hrtf direct;
        AmbisonicDecoder decoder;
        bool active = false, decoding = false, directActive = false;
    };
}
