#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace parallax
{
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
                {
                    sections[i].damped = g + damping[i];
                    sections[i].a = 1.0 / (1.0 + g * sections[i].damped);
                }
            }
            double x = input;
            for (size_t i = 0; i < sections.size(); ++i)
            {
                auto& s = sections[i];
                const double high = (x - s.damped * s.band - s.low) * s.a;
                const double step = g * high;
                const double band = s.band + step;
                s.band = band + step;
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
        struct Section { double band = 0, low = 0, a = 0, damped = 0; };
        static constexpr std::array<double, 3> damping { 1.9318516526, 1.4142135624, 0.5176380902 };
        std::array<Section, 3> sections {};
        double sampleRate = 48000, g = 0;
        float previousHz = 0;
    };
}
