#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace parallax
{
    struct Stereo
    {
        float left, right;
    };

    // y[n] = g x[n] + x[n-D] - g y[n-D]. Un solo anello per sezione.
    class AllPass
    {
    public:
        void prepare(double sampleRate, int delayAt48k, float g)
        {
            coefficient = g;
            delay.assign(static_cast<size_t>(std::max(1L, std::lround(delayAt48k * sampleRate / 48000.0))), 0.0f);
            position = 0;
        }

        float process(float input) noexcept
        {
            const float output = coefficient * input + delay[position];
            delay[position] = input - coefficient * output;
            if (++position == delay.size())
                position = 0;
            return output;
        }

    private:
        std::vector<float> delay;
        size_t position = 0;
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

    private:
        struct Section { double band = 0, low = 0, a = 0; };
        static constexpr std::array<double, 3> damping { 1.9318516526, 1.4142135624, 0.5176380902 };
        std::array<Section, 3> sections {};
        double sampleRate = 48000, g = 0;
        float previousHz = 0;
    };

    class PseudoStereo
    {
    public:
        void prepare(double rate)
        {
            // Le prime tre coppie riprendono il laboratorio a 48 kHz.
            const int delaysA[] { 31, 73, 137, 59, 101 };
            const int delaysB[] { 43, 89, 113, 67, 127 };
            const float gainsA[] { 0.50f, -0.60f, 0.40f, -0.32f, 0.51f };
            const float gainsB[] { -0.45f, 0.55f, -0.35f, 0.38f, -0.47f };
            for (size_t i = 0; i < a.size(); ++i)
            {
                a[i].prepare(rate, delaysA[i], gainsA[i]);
                b[i].prepare(rate, delaysB[i], gainsB[i]);
            }
            bass.prepare(rate);
            release = static_cast<float>(1.0 - std::exp(-1.0 / (0.050 * rate)));
            sideTrim = outputTrim = 1.0f;
            bypassStep = static_cast<float>(1.0 / (0.010 * rate));
            bypass = 0;
            ready = true;
        }

        Stereo process(Stereo dry, const std::array<float, 3>& character, float cutoffHz,
                       float width, float mix, float gain, bool bypassed) noexcept
        {
            if (! ready)
                return dry;
            // Tenere calde anche le sezioni 4 e 5 evita di riavviare la coda
            // passando da Natural a Soft o Diffuse a metà di un blocco.
            float x = 0.5f * dry.left + 0.5f * dry.right;
            float y = x;
            float difference = 0;
            for (size_t i = 0; i < a.size(); ++i)
            {
                x = a[i].process(x);
                y = b[i].process(y);
                if (i >= 2)
                    difference += character[i - 2] * depth[i - 2] * (x - y);
            }
            const float side = 0.5f * bass.process(difference, cutoffHz);
            const float delta = side * width * mix * gain;
            const float l = gain * dry.left;
            const float r = gain * dry.right;

            // Prima si riduce solo il Side aggiunto. Se il segnale diretto
            // supera il fondo scala si applica lo stesso fattore a L e R.
            const float margin = std::max(0.0f, 1.0f - std::max(std::abs(l), std::abs(r)));
            const float magnitude = std::abs(delta);
            sideTrim = recover(sideTrim, magnitude > margin ? margin / magnitude : 1.0f);
            const float wetL = l + delta * sideTrim;
            const float wetR = r - delta * sideTrim;
            const float peak = std::max(std::abs(wetL), std::abs(wetR));
            outputTrim = recover(outputTrim, peak > 1.0f ? 1.0f / peak : 1.0f);
            const Stereo out { std::clamp(wetL * outputTrim, -1.0f, 1.0f),
                               std::clamp(wetR * outputTrim, -1.0f, 1.0f) };

            bypass = std::clamp(bypass + (bypassed ? bypassStep : -bypassStep), 0.0f, 1.0f);
            if (bypass == 1.0f)
                return dry;
            return { out.left + bypass * (dry.left - out.left),
                     out.right + bypass * (dry.right - out.right) };
        }

    private:
        float recover(float previous, float required) const noexcept
        {
            const auto next = previous + (1.0f - previous) * release;
            return std::min(required, next == previous ? 1.0f : next);
        }

        static constexpr std::array<float, 3> depth { 0.40f, 0.27f, 0.55f };
        std::array<AllPass, 5> a, b;
        SideHighPass bass;
        bool ready = false;
        float release = 0, sideTrim = 1, outputTrim = 1, bypass = 0, bypassStep = 0;
    };
}
