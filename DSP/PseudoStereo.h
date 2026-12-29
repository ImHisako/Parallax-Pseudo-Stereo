#pragma once

#include "Analysis.h"
#include "Controls.h"
#include "Correlation.h"
#include "Motion.h"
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

    // Butterworth del sesto ordine sul solo Side. Le tre sezioni a variabili
    // di stato conservano la storia anche durante la rampa del taglio.
    class SideHighPass
    {
    public:
        void prepare(double rate) noexcept
        {
            sampleRate = rate;
            previousHz = 0;
            sections = {};
        }

        float process(float input, float hz) noexcept
        {
            if (hz != previousHz)
            {
                previousHz = hz;
                g = std::tan(3.141592653589793 * std::min(double(hz) / sampleRate, 0.45));
                for (size_t i = 0; i < sections.size(); ++i)
                    sections[i].a = 1.0 / (1.0 + g * (g + damping[i]));
            }
            double x = input;
            for (size_t i = 0; i < sections.size(); ++i)
            {
                auto& s = sections[i];
                const double high = (x - (damping[i] + g) * s.band - s.low) * s.a;
                const double band = s.band + g * high;
                s.band = band + g * high;
                s.low += 2.0 * g * band;
                x = high;
            }
            return static_cast<float>(x);
        }

        void reset() noexcept
        {
            for (auto& s : sections) s.band = s.low = 0;
        }

    private:
        struct Section { double band = 0, low = 0, a = 0; };
        static constexpr std::array<double, 3> damping { 1.9318516526, 1.4142135624, 0.5176380902 };
        std::array<Section, 3> sections {};
        double sampleRate = 48000, g = 0;
        float previousHz = 0;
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
            assistant.prepare(rate);
            release = static_cast<float>(1.0 - std::exp(-1.0 / (0.050 * rate)));
            sideTrim = outputTrim = 1.0f;
            scene = {};
            bypassStep = static_cast<float>(1.0 / (0.010 * rate));
            bypass = 0;
            ready = true;
        }

        void reset() noexcept
        {
            resetWetPath();
            oscillator.reset();
            adaptation.reset();
            assistant.reset();
            bypass = 0;
            scene = {};
        }

        Stereo process(Stereo dry, const Controls& c, bool bypassed) noexcept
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
                assistant.process(mid, original, 0, c, SourceKind::quiet);
                adaptation.observe(dry, false, c.monoSafe);
                scene = dry;
                return dry;
            }
            const bool needSpectrum = c.fullAutoPan < 1 && (c.transientPreserve > 0 || c.autoMode > 0);
            const auto allowed = analysis.process(mid, original, c.transientPreserve, needSpectrum);
            // Togliere i bassi anche prima della modulazione evita di
            // trasportarli sopra il taglio con un movimento veloce.
            const float movingLow = movingBass.process(allowed[0], c.bassMonoHz);
            const float pan = oscillator.process(c);
            const float spread = bands[0].process(allowed[0], c.character)
                               + bands[1].process(allowed[1], c.character)
                               + pan * (c.lowMotion * movingLow + c.highMotion * allowed[1]);
            const float side = bass.process(spread, c.bassMonoHz);
            const float width = assistant.process(mid, original, side * c.width, c, analysis.spectrum().source);
            const float delta = side * width * c.mix * adaptation.get() * c.gain;
            const float l = c.gain * inputL;
            const float r = c.gain * inputR;

            // Prima si riduce solo il Side aggiunto. Se il segnale diretto
            // supera il fondo scala si applica lo stesso fattore a L e R.
            const float margin = std::max(0.0f, 1.0f - std::max(std::abs(l), std::abs(r)));
            const float magnitude = std::abs(delta);
            sideTrim = recover(sideTrim, magnitude > margin ? margin / magnitude : 1.0f);
            // Full Auto Pan sposta tutto il Mid, bassi inclusi. La media L/R resta
            // costante prima del limitatore. Il dry stereo rimane intatto a Mix zero.
            const float wet = c.fullAutoPan * c.mix;
            const float position = oscillator.fullPan() * c.panDepth * (1 - 2 * c.panReverse);
            const float voice = wet * (mid * c.gain);
            const float spreadOnly = (1 - c.fullAutoPan) * (delta * sideTrim);
            const float wetL = (1 - wet) * l + voice * (1 - position) + spreadOnly;
            const float wetR = (1 - wet) * r + voice * (1 + position) - spreadOnly;
            const float peak = std::max(std::abs(wetL), std::abs(wetR));
            outputTrim = recover(outputTrim, peak > 1.0f ? 1.0f / peak : 1.0f);
            const Stereo out { std::clamp(wetL * outputTrim, -1.0f, 1.0f),
                               std::clamp(wetR * outputTrim, -1.0f, 1.0f) };

            scene = out;
            adaptation.observe(out, ! bypassed && c.fullAutoPan < 1 && c.width * c.mix > 0.0001f, c.monoSafe);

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

    private:
        static float clean(float x) noexcept
        {
            // FTZ/DAZ agisce sulle operazioni aritmetiche, non sulle copie in bypass.
            return std::isfinite(x) && std::abs(x) >= std::numeric_limits<float>::min() ? x : 0.0f;
        }

        void resetWetPath() noexcept
        {
            analysis.reset();
            for (auto& band : bands) band.reset();
            bass.reset();
            movingBass.reset();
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
        WidthAssistant assistant;
        bool ready = false;
        float release = 0, sideTrim = 1, outputTrim = 1, bypass = 0, bypassStep = 0;
    };
}
