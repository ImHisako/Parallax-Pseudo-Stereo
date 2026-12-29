#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace parallax
{
    struct Stereo { float left, right; };

    struct CorrelationReading
    {
        float value = 0;
        bool valid = false;
    };

    // Pearson a media rimossa. L'anello avanza di un campione anche con
    // blocchi host irregolari. La lettura non valida è distinta da zero.
    class Correlation
    {
    public:
        void prepare(double rate)
        {
            ring.resize(size_t(std::max(1L, std::lround(0.050 * rate))));
            hop = std::max(1, int(std::lround(0.005 * rate)));
            reset();
        }

        void reset() noexcept
        {
            untilUpdate = int(ring.size());
            index = 0;
            filled = false;
            left = right = ll = rr = lr = 0;
            reading = {};
        }

        bool push(Stereo v) noexcept
        {
            // Dopo reset la finestra si riempie prima di sottrarre dati passati.
            if (filled)
                accumulate(ring[index].left, ring[index].right, -1.0);
            ring[index] = v;
            accumulate(v.left, v.right, 1.0);
            if (++index == ring.size())
            {
                index = 0;
                filled = true;
            }
            if (--untilUpdate > 0)
                return false;
            untilUpdate = hop;
            const double n = double(ring.size());
            const double varL = ll - left * left / n, varR = rr - right * right / n;
            if (std::min(ll, rr) <= 1.e-6 * n || std::min(varL, varR) <= 1.e-12 * n)
                reading = {};
            else
                reading = { float(std::clamp((lr - left * right / n) / std::sqrt(varL * varR),
                                             -1.0, 1.0)), true };
            return true;
        }

        CorrelationReading get() const noexcept { return reading; }

    private:
        void accumulate(double l, double r, double sign) noexcept
        {
            left += sign * l;
            right += sign * r;
            ll += sign * l * l;
            rr += sign * r * r;
            lr += sign * l * r;
        }

        std::vector<Stereo> ring;
        size_t index = 0;
        bool filled = false;
        int hop = 1, untilUpdate = 1;
        double left = 0, right = 0, ll = 0, rr = 0, lr = 0;
        CorrelationReading reading;
    };

    class AdaptiveWidth
    {
    public:
        void prepare(double rate)
        {
            meter.prepare(rate);
            down = float(-std::expm1(-1.0 / (0.010 * rate)));
            up = float(-std::expm1(-1.0 / (0.150 * rate)));
            clearFeedback();
        }

        void reset() noexcept
        {
            meter.reset();
            clearFeedback();
        }

        void observe(Stereo output, bool active, float monoSafe) noexcept
        {
            const bool tick = meter.push(output);
            if (! active || monoSafe <= 0)
            {
                low = high = 0;
                if (monoSafe <= 0)
                    target = 1;
            }
            else if (tick)
            {
                const auto r = meter.get();
                low = r.valid && r.value < 0.10f ? low + 1 : 0;
                high = r.valid && r.value > 0.25f ? high + 1 : 0;
                // 11 letture consecutive distano 50 ms dal primo rilevamento.
                if (low >= 11)
                {
                    target = std::max(0.05f, 0.9f * target);
                    low = 1;
                }
                if (high >= 11)
                {
                    target = std::min(1.0f, target + 0.02f);
                    high = 1;
                }
            }

            // La misura di n influenza solo n+1. Nessuna correzione del dry.
            const float wanted = 1.0f - monoSafe * (1.0f - target);
            factor += (wanted < factor ? down : up) * (wanted - factor);
            if (std::abs(wanted - factor) < 0.0005f)
                factor = wanted;
        }

        float get() const noexcept { return factor; }
        CorrelationReading correlation() const noexcept { return meter.get(); }

    private:
        void clearFeedback() noexcept
        {
            target = factor = 1;
            low = high = 0;
        }

        Correlation meter;
        float factor = 1, target = 1, down = 0, up = 0;
        int low = 0, high = 0;
    };
}
