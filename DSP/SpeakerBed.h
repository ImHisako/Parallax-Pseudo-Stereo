#pragma once
#include "Spatial.h"

namespace parallax
{
    // Ordine logico SMPTE. L'host può usare indici diversi per i canali.
    class SpeakerBed
    {
    public:
        using Frame = std::array<float, 10>;

        void prepare(double rate, bool elevated)
        {
            atmos = elevated;
            trajectory.prepare(rate);
            bass.prepare(rate);
            pole = float(-std::expm1(-6.283185307179586 * 120 / rate));
            step = float(1 / (0.01 * rate));
            reset();
        }

        void reset() noexcept
        {
            trajectory.reset();
            bass.reset();
            bypass = low = sub = 0;
        }

        float turns() const noexcept { return trajectory.turns(); }

        Frame process(float left, float right, const Controls& c, bool bypassed) noexcept
        {
            left = spatialInput(left);
            right = spatialInput(right);
            const float mid = 0.5f * (left + right);
            const float side = 0.5f * (left - right);
            const auto d = trajectory.next(c);
            const float moving = bass.process(mid, c.bassMonoHz);
            low += pole * (mid - low);
            sub += pole * (low - sub);
            bypass = std::clamp(bypass + (bypassed ? step : -step), 0.0f, 1.0f);
            const float wet = c.mix * (1 - bypass) * c.gain;
            const float direct = (1 - c.mix) * (1 - bypass) * c.gain + bypass;
            // Solo la sorgente mobile esclude i bassi dal movimento.
            const float directional = mid + c.orbit * (moving - mid);
            const float height = atmos ? std::max(0.0f, d.z) : 0;
            const float x = d.x, y = d.y;
            Frame result {};
            const auto lobe = [](float dot)
            {
                const float v = std::max(0.0f, dot);
                return v * v;
            };
            result[0] = lobe(0.8660254f * x + 0.5f * y);
            result[1] = lobe(0.8660254f * x - 0.5f * y);
            result[2] = lobe(x);
            if (atmos)
            {
                result[4] = lobe(y);
                result[5] = lobe(-y);
                result[6] = lobe(-0.7071068f * x + 0.7071068f * y);
                result[7] = lobe(-0.7071068f * x - 0.7071068f * y);
                result[8] = height * (1 + y);
                result[9] = height * (1 - y);
            }
            else
            {
                result[4] = lobe(-0.3420201f * x + 0.9396926f * y);
                result[5] = lobe(-0.3420201f * x - 0.9396926f * y);
            }
            // Ai poli privi di diffusore corrispondente si torna gradualmente al centro.
            result[2] += std::max(0.0f, 0.04f - x*x - y*y - height*height);
            float norm = 0;
            for (float v : result) norm += v*v;
            const float spatial = wet * directional / std::sqrt(std::max(1.e-12f, norm));
            for (auto& v : result) v *= spatial;
            result[0] += left * direct + side * wet;
            result[1] += right * direct - side * wet;
            result[2] += (mid - directional) * wet;
            result[3] = 0.25f * wet * c.lfeSend * sub;
            float peak = 1;
            for (float v : result) peak = std::max(peak, std::abs(v));
            if (peak > 1)
                for (auto& v : result) v /= peak;
            return result;
        }

    private:
        Trajectory trajectory;
        SpatialBass bass;
        bool atmos = false;
        float bypass = 0, step = 0, pole = 0, low = 0, sub = 0;
    };
}
