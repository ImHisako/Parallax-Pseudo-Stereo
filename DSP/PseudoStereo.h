#pragma once

#include "Analysis.h"
#include "Controls.h"
#include "Correlation.h"
#include "Motion.h"
#include "ParametricStereo.h"
#include "Simd.h"
#include "Spatial.h"
#include "VoiceScene.h"
#include "WidthAssistant.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <type_traits>
#include <vector>

namespace parallax
{
    // Due bande × due catene all-pass. Un solo indice di scrittura avanza
    // le venti linee, mantenendo ritardi e coefficienti della versione 1.2.
    class Decorrelator
    {
        using Quad = std::array<float, 4>;
        using Pair = std::array<float, 2>;
        struct Stage
        {
            Quad gains;
            std::array<size_t, 4> taps;
            std::vector<Quad> history;
        };
    public:
        void prepare(double rate)
        {
            constexpr int delaysA[] { 31, 73, 137, 59, 101 };
            constexpr int delaysB[] { 43, 89, 113, 67, 127 };
            constexpr float gainsA[] { 0.50f, -0.60f, 0.40f, -0.32f, 0.51f };
            constexpr float gainsB[] { -0.45f, 0.55f, -0.35f, 0.38f, -0.47f };
            const auto delay = [rate](int n) { return size_t(std::max(1L, std::lround(n * rate / 48000))); };
            size_t length = 2;
            while (length <= delay(137)) length *= 2;
            mask = length - 1;
            for (size_t i = 0; i < stages.size(); ++i)
            {
                auto& s = stages[i];
                s.gains = { gainsA[i], gainsB[i], gainsA[i], gainsB[i] };
                s.taps = { delay(delaysA[i]), delay(delaysB[i]), delay(delaysA[i]/2), delay(delaysB[i]/2) };
                s.history.resize(length);
            }
            reset();
        }

        void reset() noexcept { cursor = valid = 0; }

        Pair process(const Pair& bands, const std::array<float, 3>& character) noexcept
        {
            const auto result = valid < mask ? render<true>(bands, character) : render<false>(bands, character);
            cursor = (cursor + 1) & mask;
            if (valid < mask) ++valid;
            return result;
        }

    private:
        template<bool filling>
        Pair render(const Pair& bands, const std::array<float, 3>& character) noexcept
        {
            constexpr float depth[] { 0.40f, 0.27f, 0.55f };
            Pair difference {};
           #if PARALLAX_HAS_SSE2
            auto x = _mm_setr_ps(bands[0], bands[0], bands[1], bands[1]);
           #else
            Quad x { bands[0], bands[0], bands[1], bands[1] };
           #endif
            for (size_t i = 0; i < stages.size(); ++i)
            {
                auto& s = stages[i];
                const auto read = [&](size_t j)
                {
                    if (filling && valid < s.taps[j]) return 0.0f;
                    return s.history[(cursor - s.taps[j]) & mask][j];
                };
                auto& write = s.history[cursor];
                Quad y;
               #if PARALLAX_HAS_SSE2
                const auto g = _mm_loadu_ps(s.gains.data());
                const auto past = _mm_setr_ps(read(0), read(1), read(2), read(3));
                const auto out = _mm_add_ps(_mm_mul_ps(g, x), past);
                _mm_storeu_ps(write.data(), _mm_sub_ps(x, _mm_mul_ps(g, out)));
                _mm_storeu_ps(y.data(), out);
                x = out;
               #else
                for (size_t j = 0; j < 4; ++j)
                {
                    y[j] = s.gains[j] * x[j] + read(j);
                    write[j] = x[j] - s.gains[j] * y[j];
                }
                x = y;
               #endif
                if (i >= 2)
                {
                    const float weight = character[i-2] * depth[i-2];
                    difference[0] += weight * (y[0] - y[1]);
                    difference[1] += weight * (y[2] - y[3]);
                }
            }
            return { 0.5f * difference[0], 0.5f * difference[1] };
        }

        std::array<Stage, 5> stages;
        size_t cursor = 0, valid = 0, mask = 0;
    };

    class PseudoStereo
    {
    public:
        void prepare(double rate)
        {
            analysis.prepare({ rate });
            decorrelator.prepare(rate);
            adaptation.prepare(rate);
            bass.prepare(rate);
            movingBass.prepare(rate);
            oscillator.prepare(rate);
            spatial.prepare(rate);
            stage.prepare(rate);
            assistant.prepare(rate);
            parametric.prepare(rate);
            release = static_cast<float>(1.0 - std::exp(-1.0 / (0.050 * rate)));
            sideTrim = outputTrim = 1.0f;
            scene = {};
            bypassStep = static_cast<float>(1.0 / (0.010 * rate));
            bypass = 0;
            classicActive = false;
            ready = true;
        }

        void reset() noexcept
        {
            resetWetPath();
            oscillator.reset();
            spatial.reset();
            adaptation.reset();
            assistant.reset();
            bypass = 0;
            scene = {};
        }

        Stereo process(Stereo dry, const Controls& c, bool bypassed, const Ambisonic* field = nullptr) noexcept
        {
            return render<false>(dry, c, bypassed, field);
        }

        // Il ramo stabile risolve la selezione del percorso una sola volta
        // per blocco. Le rampe, il bypass e il monitor passano dal ramo generale.
        void processBlock(float* left, float* right, const float* inputRight, int frames,
                          const Controls& c, bool bypassed) noexcept
        {
            const auto renderBlock = [&](auto full)
            {
                for (int i = 0; i < frames; ++i)
                {
                    const auto y = render<decltype(full)::value>({left[i], inputRight[i]}, c, bypassed, nullptr);
                    left[i] = y.left;
                    right[i] = y.right;
                }
            };
            stage.beginBlock(c.scene);
            if (ready && ! bypassed && bypass == 0 && c.fixedPan == 0 && c.monoCheck == 0
                && c.scene.reactive == 1 && c.scene.objects == 1 && c.scene.guard == 1)
                renderBlock(std::true_type {});
            else
                renderBlock(std::false_type {});
            stage.endBlock();
        }

    private:
        template<bool full>
        Stereo render(Stereo dry, const Controls& c, bool bypassed, const Ambisonic* field) noexcept
        {
            if (! full && ! ready)
                return dry;
            dry = { clean(dry.left), clean(dry.right) };
            // Riserva margine ai prodotti e alle potenze della FFT anche se
            // l'host consegna float finiti anomali. Il bypass conserva il dry.
            constexpr float bound = 0x1p32f;
            const float inputL = std::clamp(dry.left, -bound, bound);
            const float inputR = std::clamp(dry.right, -bound, bound);
            const float mid = 0.5f * (inputL + inputR);
            const float original = 0.5f * (inputL - inputR);
            if (! full && bypassed && bypass == 1.0f)
            {
                // Mantieni tempo, acquisizione del riferimento e misura L/R.
                // A rampa conclusa nessun crossover, FFT o ritardo da far avanzare.
                oscillator.process(c, false);
                if (c.spatial > 0) spatial.advance(c);
                assistant.process(mid, original, 0, c, SourceKind::quiet);
                adaptation.observe(dry, false, c.monoSafe);
                scene = dry;
                return dry;
            }
            const auto& sc = c.scene;
            const float mainWeight = full ? 1.0f : field ? 0.0f : std::max(sc.enabled, sc.reactive);
            const bool positioned = ! full && ! field && c.fixedPan >= 1;
            const float stageWeight = std::max(mainWeight, field ? 0.0f : sc.multiWeight());
            const bool useStage = full || (! field && ! positioned && (stageWeight > 0 || sc.objects > 0));
            const float space = field ? 1.0f : c.spatial;
            const float fullPan = full ? 0 : (1 - space) * (1 - std::max(stageWeight, sc.objects)) * c.fullAutoPan;
            float side = 0;
            const bool classic = ! positioned && space < 1 && stageWeight < 1;
            const float pan = oscillator.process(c, classic);
            if (classic)
            {
                classicActive = true;
                const bool needSpectrum = fullPan < 1 && c.liveMode < 1
                    && (c.transientPreserve > 0 || c.autoMode > 0 || c.neuralStereo > 0);
                const auto allowed = analysis.process(mid, original, c.transientPreserve, needSpectrum);
                // Rimuovere i bassi prima della modulazione evita di
                // trasportarli sopra il taglio con un movimento veloce.
                const float movingLow = movingBass.process(allowed[0], c.bassMonoHz);
                const auto decorrelated = parametric.process(analysis, c, decorrelator.process(allowed, c.character));
                const float spread = decorrelated[0] + decorrelated[1]
                                   + pan * (c.lowMotion * movingLow + c.highMotion * allowed[1]);
                side = bass.process(spread, c.bassMonoHz);
            }
            else if (classicActive)
            {
                analysis.resetBands();
                clearClassic();
            }
            float colour = 0;
            const bool spatialAudible = ! positioned && space > 0 && stageWeight < 1;
            const float attack = spatialAudible || useStage
                ? analysis.spatialAttack(mid, ! classic, c.autoMode > 0 && c.liveMode < 1) : 0;
            if (spatialAudible)
            {
                const auto cues = spatial.process(mid, c, attack, field);
                side = (1 - space) * side + space * cues.side;
                colour = space * cues.mid * c.mix * std::min(c.width, 1.0f);
            }
            else
            {
                if (! useStage) analysis.resetSpatial();
                if (space > 0) { spatial.clearAudio(); spatial.advance(c); }
                else spatial.reset();
            }
            if (useStage)
            {
                const auto cues = stage.process<full>(mid, c, mainWeight, attack);
                side = (1 - stageWeight) * side + cues.side;
                colour = (1 - stageWeight) * colour + cues.mid * c.mix * std::min(c.width, 1.0f);
            }
            else stage.stop();
            const float width = assistant.process(mid, original, side * c.width, c, analysis.spectrum().source);
            const float added = stage.protect(mid, side * width * c.mix * adaptation.get(), full ? 1 : field ? 0 : sc.guard);
            const float delta = added * c.gain;
            const float l = c.gain * (inputL + colour);
            const float r = c.gain * (inputR + colour);

            // Prima si riduce solo il Side aggiunto. Se il segnale diretto
            // supera il fondo scala si applica lo stesso fattore a L e R.
            const float margin = std::max(0.0f, 1.0f - std::max(std::abs(l), std::abs(r)));
            const float magnitude = std::abs(delta);
            sideTrim = recover(sideTrim, magnitude > margin ? margin / magnitude : 1.0f);
            // Full Auto Pan sposta tutto il Mid, bassi inclusi. La media L/R resta
            // costante prima del limitatore. Il dry stereo rimane intatto a Mix zero.
            const float spreadOnly = delta * sideTrim;
            float wetL = l + spreadOnly, wetR = r - spreadOnly;
            if (fullPan > 0)
            {
                const float wet = fullPan * c.mix;
                const float position = oscillator.fullPan() * c.panDepth * (1 - 2 * c.panReverse);
                const float voice = wet * (mid * c.gain);
                wetL = (1 - wet) * l + voice * (1 - position) + (1 - fullPan) * spreadOnly;
                wetR = (1 - wet) * r + voice * (1 + position) - (1 - fullPan) * spreadOnly;
            }
            // Posizione fissa per ingressi mono/stereo, anche a Mix zero.
            // La legge lineare conserva il Mid e azzera il lato opposto agli
            // estremi. La rampa riattiva gli effetti prima del rientro.
            const float fixed = full || field ? 0.0f : c.fixedPan;
            if (fixed > 0)
            {
                const float voice = mid * c.gain * fixed;
                wetL = (1 - fixed) * wetL + voice * (1 - c.voicePan);
                wetR = (1 - fixed) * wetR + voice * (1 + c.voicePan);
            }
            const float peak = std::max(std::abs(wetL), std::abs(wetR));
            outputTrim = recover(outputTrim, peak > 1.0f ? 1.0f / peak : 1.0f);
            const Stereo out { std::clamp(wetL * outputTrim, -1.0f, 1.0f),
                               std::clamp(wetR * outputTrim, -1.0f, 1.0f) };

            scene = out;
            adaptation.observe(out, ! bypassed && fixed < 1 && fullPan < 1 && c.width * c.mix > 0.0001f, c.monoSafe);

            if (full || (! bypassed && bypass == 0 && c.monoCheck == 0))
                return out;
            bypass = std::clamp(bypass + (bypassed ? bypassStep : -bypassStep), 0.0f, 1.0f);
            if (bypass == 1.0f)
            {
                resetWetPath();
                scene = dry;
                return dry;
            }
            // Il monitor non alimenta il feedback. A rampa completa usare
            // lo stesso campione per entrambi i canali, senza residui di Side.
            const float centre = 0.5f * (out.left + out.right);
            const auto monitor = [&](float channel)
            {
                return c.monoCheck >= 1 ? centre : channel + c.monoCheck * (centre - channel);
            };
            const float left = monitor(out.left), right = monitor(out.right);
            return { left + bypass * (dry.left - left),
                     right + bypass * (dry.right - right) };
        }

    public:
        const Analysis& getAnalysis() const noexcept { return analysis; }
        CorrelationReading correlation() const noexcept { return adaptation.correlation(); }
        float widthFactor() const noexcept { return adaptation.get(); }
        float sideFactor() const noexcept { return bypass == 1.0f ? 1.0f : adaptation.get() * sideTrim; }
        float limiterGain() const noexcept { return outputTrim; }
        Stereo stereoScene() const noexcept { return scene; }
        float referenceRatio() const noexcept { return assistant.referenceRatio(); }
        float spatialTurns() const noexcept { return spatial.turns(); }
        Direction sceneDirection(size_t i) const noexcept { return stage.direction(i); }
        float sceneDistance(size_t i) const noexcept { return stage.distance(i); }

    private:
        static float clean(float x) noexcept
        {
            // FTZ/DAZ agisce sulle operazioni aritmetiche, non sulle copie in bypass.
            return std::isfinite(x) && std::abs(x) >= std::numeric_limits<float>::min() ? x : 0.0f;
        }

        void clearClassic() noexcept
        {
            decorrelator.reset();
            bass.reset();
            movingBass.reset();
            parametric.reset();
            classicActive = false;
        }

        void resetWetPath() noexcept
        {
            analysis.reset();
            clearClassic();
            spatial.clearAudio();
            stage.reset();
            sideTrim = outputTrim = 1;
        }

        float recover(float previous, float required) const noexcept
        {
            const auto next = previous + (1.0f - previous) * release;
            return std::min(required, next == previous ? 1.0f : next);
        }

        Analysis analysis;
        Stereo scene {};
        Decorrelator decorrelator;
        AdaptiveWidth adaptation;
        SideHighPass bass, movingBass;
        Motion oscillator;
        SpatialRenderer spatial;
        VoiceScene stage;
        WidthAssistant assistant;
        ParametricStereo parametric;
        bool ready = false, classicActive = false;
        float release = 0, sideTrim = 1, outputTrim = 1, bypass = 0, bypassStep = 0;
    };
}
