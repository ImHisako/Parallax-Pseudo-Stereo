#pragma once

#include "Controls.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace parallax
{
    class Motion
    {
    public:
        void prepare(double rate) noexcept
        {
            period = 1.0 / rate;
            slew = float(-std::expm1(-period / 0.004));
            reset();
        }

        void reset() noexcept
        {
            phase = 0;
            cycle = 0;
            output = 0;
            full = 1;
            previousShot = previousTrigger = finished = false;
        }

        float process(const Controls& c, bool audible = true) noexcept
        {
            if (c.oneShot && (! previousShot || c.trigger != previousTrigger))
            {
                phase = 0;
                finished = false;
            }
            previousShot = c.oneShot;
            previousTrigger = c.trigger;
            if (! c.oneShot)
                finished = false;

            float target = 0, panTarget = 0;
            if (! finished)
            {
                if (audible && c.fullAutoPan > 0)
                {
                    const double p = phase + c.humanize * noise(cycle + 91u) * 0.24 * phase * (1.0 - phase);
                    // Il primo estremo è a destra. Un breve tratto piatto garantisce
                    // il silenzio esatto sul canale opposto anche con rate frazionari.
                    const float position = c.shape == Wave::sine ? float(std::cos(6.283185307179586 * p))
                                         : c.shape == Wave::triangle ? -wave(p, c) : wave(p, c);
                    panTarget = std::clamp(1.03f * position, -1.0f, 1.0f);
                }
                if (audible && c.motion * c.depth > 0 && c.fullAutoPan < 1)
                {
                    // La deformazione si annulla a entrambi gli estremi del ciclo.
                    const double bend = c.humanize * noise(cycle + 91u) * 0.24;
                    const double p = phase + bend * phase * (1.0 - phase);
                    const double q = p + c.phaseOffset;
                    const float left = wave(p, c);
                    const float right = c.phaseOffset == 0.5f && c.shape == Wave::sine
                        ? -left : wave(q - std::floor(q), c);
                    target = 0.5f * (left - right) * c.motion * c.depth;
                    if (c.oneShot)
                        target *= float(std::min(1.0, 16.0 * std::min(phase, 1.0 - phase)));
                }
                phase += c.rateHz * period;
                if (phase >= 1.0)
                {
                    phase -= 1.0;
                    ++cycle;
                    finished = c.oneShot;
                }
            }

            // Limite di pendenza anche per Square e per le modifiche della forma.
            const float step = float(500.0 * period);
            full += std::clamp(panTarget - full, -step, step);
            // Filtra anche cambio di forma, reset, fronti della quadra e fine corsa.
            output += slew * (target - output);
            if (target == 0 && std::abs(output) < 1.e-8f)
                output = 0;
            return output;
        }

        float fullPan() const noexcept { return full; }
        bool complete() const noexcept { return finished; }

    private:
        static float noise(uint32_t n) noexcept
        {
            n += 0x9e3779b9u;
            n ^= n >> 16;
            n *= 0x7feb352du;
            n ^= n >> 15;
            n *= 0x846ca68bu;
            n ^= n >> 16;
            return float(n >> 8) * (2.0f / 16777215.0f) - 1.0f;
        }

        float wave(double p, const Controls& c) const noexcept
        {
            switch (c.shape)
            {
                case Wave::sine:     return float(std::sin(6.283185307179586 * p));
                case Wave::triangle: return float(1.0 - 4.0 * std::abs(p - 0.5));
                case Wave::square:   return p < 0.5 ? 1.0f : -1.0f;
                case Wave::random:
                {
                    // Quattro nodi per giro. Il filtro finale limita anche
                    // il passaggio a un nuovo gruppo di valori casuali.
                    const auto i = uint32_t(p * 4);
                    const float t = float(p * 4 - i);
                    const float a = noise(4 * cycle + i);
                    const float b = noise(4 * cycle + i + 1);
                    return a + t * t * (3 - 2 * t) * (b - a);
                }
                case Wave::draw:
                {
                    const auto i = size_t(p * 8);
                    return c.curve[i] + float(p * 8 - i) * (c.curve[(i + 1) % 8] - c.curve[i]);
                }
            }
            return 0;
        }

        double period = 0, phase = 0;
        uint32_t cycle = 0;
        float slew = 0, output = 0, full = 1;
        bool previousShot = false, previousTrigger = false, finished = false;
    };
}
