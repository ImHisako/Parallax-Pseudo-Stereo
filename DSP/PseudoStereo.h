#pragma once

#include "Analysis.h"
#include "Controls.h"
#include "Correlation.h"
#include "Motion.h"
#include "ParametricStereo.h"
#include "Spatial.h"
#include "WidthAssistant.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <vector>

namespace parallax
{
    // y[n] = g x[n] + x[n-D] - g y[n-D]. Un solo anello per sezione.
    class AllPass
    {
    public:
        void prepare(double sampleRate, int delayAt48k, float g)
        {
            coefficient = g;
            delay.assign(static_cast<size_t>(std::max(1L, std::lround(delayAt48k * sampleRate / 48000.0))), 0.0f);
            position = 0;
            invalid = 0;
        }

        // Azzeramento logico, senza percorrere tutto il ritardo sul thread audio.
        void reset() noexcept { invalid = delay.size(); }

        float process(float input) noexcept
        {
            const float previous = invalid == 0 ? delay[position] : 0.0f;
            if (invalid != 0) --invalid;
            const float output = coefficient * input + previous;
            delay[position] = input - coefficient * output;
            if (++position == delay.size())
                position = 0;
            return output;
        }

    private:
        std::vector<float> delay;
        size_t position = 0, invalid = 0;
        float coefficient = 0;
    };

    class Decorrelator
    {
    public:
        void prepare(double rate, bool upper)
        {
            // Le prime tre coppie riprendono il laboratorio a 48 kHz.
            const int delaysA[] { 31, 73, 137, 59, 101 };
            const int delaysB[] { 43, 89, 113, 67, 127 };
            const float gainsA[] { 0.50f, -0.60f, 0.40f, -0.32f, 0.51f };
            const float gainsB[] { -0.45f, 0.55f, -0.35f, 0.38f, -0.47f };
            for (size_t i = 0; i < a.size(); ++i)
            {
                a[i].prepare(rate, upper ? delaysA[i] / 2 : delaysA[i], gainsA[i]);
                b[i].prepare(rate, upper ? delaysB[i] / 2 : delaysB[i], gainsB[i]);
            }
        }

        void reset() noexcept
        {
            for (auto& stage : a) stage.reset();
            for (auto& stage : b) stage.reset();
        }

        float process(float input, const std::array<float, 3>& character) noexcept
        {
            float x = input, y = input;
            float difference = 0;
            for (size_t i = 0; i < a.size(); ++i)
            {
                x = a[i].process(x);
                y = b[i].process(y);
                if (i >= 2)
                    difference += character[i - 2] * depth[i - 2] * (x - y);
            }
            return 0.5f * difference;
        }

    private:
        static constexpr std::array<float, 3> depth { 0.40f, 0.27f, 0.55f };
        std::array<AllPass, 5> a, b;
    };

    class PseudoStereo
    {
    public:
        void prepare(double rate)
        {
            analysis.prepare({ rate });
            bands[0].prepare(rate, false);
            bands[1].prepare(rate, true);
            adaptation.prepare(rate);
            bass.prepare(rate);
            movingBass.prepare(rate);
            oscillator.prepare(rate);
            spatial.prepare(rate);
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
            if (! ready)
                return dry;
            dry = { clean(dry.left), clean(dry.right) };
            // Riserva margine ai prodotti e alle potenze della FFT anche se
            // l'host consegna float finiti anomali. Il bypass conserva il dry.
            constexpr float bound = 0x1p32f;
            const float inputL = std::clamp(dry.left, -bound, bound);
            const float inputR = std::clamp(dry.right, -bound, bound);
            const float mid = 0.5f * (inputL + inputR);
            const float original = 0.5f * (inputL - inputR);
            if (bypassed && bypass == 1.0f)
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
            const float space = field ? 1.0f : c.spatial;
            const float fullPan = (1 - space) * c.fullAutoPan;
            float side = 0;
            const float pan = oscillator.process(c, space < 1);
            if (space < 1)
            {
                classicActive = true;
                const bool needSpectrum = fullPan < 1 && c.liveMode < 1
                    && (c.transientPreserve > 0 || c.autoMode > 0 || c.neuralStereo > 0);
                const auto allowed = analysis.process(mid, original, c.transientPreserve, needSpectrum);
                // Rimuovere i bassi prima della modulazione evita di
                // trasportarli sopra il taglio con un movimento veloce.
                const float movingLow = movingBass.process(allowed[0], c.bassMonoHz);
                const auto decorrelated = parametric.process(analysis, c, {
                    bands[0].process(allowed[0], c.character), bands[1].process(allowed[1], c.character) });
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
            if (space > 0)
            {
                const float attack = analysis.spatialAttack(mid, space >= 1, c.autoMode > 0 && c.liveMode < 1);
                const auto cues = spatial.process(mid, c, attack, field);
                side = (1 - space) * side + space * cues.side;
                colour = space * cues.mid * c.mix * std::min(c.width, 1.0f);
            }
            else
            {
                analysis.resetSpatial();
                spatial.reset();
            }
            const float width = assistant.process(mid, original, side * c.width, c, analysis.spectrum().source);
            const float delta = side * width * c.mix * adaptation.get() * c.gain;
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
            // estremi. Tenere attivo il motore permette il rientro senza salti.
            const float fixed = field == nullptr ? c.fixedPan : 0.0f;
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

            if (! bypassed && bypass == 0 && c.monoCheck == 0)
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

        const Analysis& getAnalysis() const noexcept { return analysis; }
        CorrelationReading correlation() const noexcept { return adaptation.correlation(); }
        float widthFactor() const noexcept { return adaptation.get(); }
        float sideFactor() const noexcept { return bypass == 1.0f ? 1.0f : adaptation.get() * sideTrim; }
        float limiterGain() const noexcept { return outputTrim; }
        Stereo stereoScene() const noexcept { return scene; }
        float referenceRatio() const noexcept { return assistant.referenceRatio(); }
        float spatialTurns() const noexcept { return spatial.turns(); }

    private:
        static float clean(float x) noexcept
        {
            // FTZ/DAZ agisce sulle operazioni aritmetiche, non sulle copie in bypass.
            return std::isfinite(x) && std::abs(x) >= std::numeric_limits<float>::min() ? x : 0.0f;
        }

        void clearClassic() noexcept
        {
            for (auto& band : bands) band.reset();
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
            sideTrim = outputTrim = 1;
        }

        float recover(float previous, float required) const noexcept
        {
            const auto next = previous + (1.0f - previous) * release;
            return std::min(required, next == previous ? 1.0f : next);
        }

        Analysis analysis;
        Stereo scene {};
        std::array<Decorrelator, 2> bands;
        AdaptiveWidth adaptation;
        SideHighPass bass, movingBass;
        Motion oscillator;
        SpatialRenderer spatial;
        WidthAssistant assistant;
        ParametricStereo parametric;
        bool ready = false, classicActive = false;
        float release = 0, sideTrim = 1, outputTrim = 1, bypass = 0, bypassStep = 0;
    };
}
