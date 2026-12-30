#pragma once
#include "Analysis.h"
#include "Controls.h"
#include "StereoWeights.h"

namespace parallax
{
    class ParametricStereo
    {
    public:
        using Pair = std::array<float, 2>;

        void prepare(double rate) noexcept
        {
            AnalysisSettings s { rate };
            follow = s.follow(18);
            recovery = s.follow(60);
            reset();
        }

        void reset() noexcept
        {
            gain = target = { 1, 1 };
            duck = { 1, 1 };
            countdown = 0;
            active = false;
        }

        static Pair infer(const std::array<float, 6>& x) noexcept
        {
            float hidden[16];
            for (size_t i = 0; i < 16; ++i)
            {
                const auto& w = weights::hidden[i];
                float value = w[6];
                for (size_t j = 0; j < x.size(); ++j) value += w[j] * x[j];
                hidden[i] = std::max(value, 0.0f);
            }
            Pair result {};
            for (size_t i = 0; i < result.size(); ++i)
            {
                const auto& w = weights::output[i];
                float value = w[16];
                for (size_t j = 0; j < 16; ++j) value += w[j] * hidden[j];
                result[i] = std::clamp(value, 0.08f, 1.15f);
            }
            return result;
        }

        // L'analisi di ingresso protegge il segnale che entra negli all-pass.
        // Il mascheramento a valle attenua anche le code dell'attacco precedente.
        Pair process(const Analysis& analysis, const Controls& c, Pair decorrelated) noexcept
        {
            if (c.neuralStereo == 0 && c.autoMode == 0 && c.artifactGuard == 0
                && (c.referenceMatch == 0 || c.tiltGain == 1) && ! active)
                return decorrelated;
            if (--countdown <= 0)
            {
                countdown = AnalysisSettings::hop;
                const auto& low = analysis.band(0);
                const auto& high = analysis.band(1);
                const auto fraction = [](const BandAnalysis& b)
                {
                    return b.sidePower / (b.midPower + b.sidePower + 1.e-10f);
                };
                const auto highShare = high.midPower / (low.midPower + high.midPower + 1.e-10f);
                const auto kind = analysis.spectrum().source;
                const float tonal = kind == SourceKind::tonal ? 1.0f : 0.0f;
                target = { 1, 1 };
                if (c.neuralStereo > 0)
                {
                    const auto y = infer({ highShare, low.mask, high.mask,
                                           fraction(low), fraction(high), tonal });
                    for (size_t i = 0; i < 2; ++i)
                        target[i] += c.neuralStereo * (y[i] - 1);
                }
                for (size_t i = 0; i < 2; ++i)
                {
                    const auto& b = analysis.band(i);
                    const float risk = std::max({ 0.20f * tonal, 0.65f * b.mask, 0.50f * fraction(b) });
                    target[i] *= 1 - c.autoMode * risk;
                    const float tilt = i == 0 ? 1 / c.tiltGain : c.tiltGain;
                    target[i] *= 1 + c.referenceMatch * (tilt - 1);
                }
            }

            active = c.artifactGuard > 0;
            for (size_t i = 0; i < 2; ++i)
            {
                const auto& b = analysis.band(i);
                gain[i] += follow * (target[i] - gain[i]);
                if (target[i] == 1 && std::abs(gain[i] - 1) < 0.0001f) gain[i] = 1;
                active = active || gain[i] != 1 || target[i] != 1;
                if (c.artifactGuard == 0)
                {
                    duck[i] = 1;
                    decorrelated[i] *= gain[i];
                    continue;
                }
                const float mask = 1 - c.artifactGuard * c.transientPreserve * b.mask;
                // Evita una coda isolata o un picco Side molto più forte
                // dell'inviluppo locale. Rilascio lento, senza toccare il Mid.
                const float ceiling = 2.5f * b.fast + 0.15f * b.slow;
                const float peak = std::abs(decorrelated[i]) * gain[i];
                const float safe = peak > ceiling ? ceiling / peak : 1;
                duck[i] = std::min(safe, duck[i] + recovery * (1 - duck[i]));
                decorrelated[i] *= gain[i] * mask * (1 - c.artifactGuard * (1 - duck[i]));
            }
            return decorrelated;
        }

    private:
        Pair gain { 1, 1 }, target { 1, 1 }, duck { 1, 1 };
        float follow = 0, recovery = 0;
        int countdown = 0;
        bool active = false;
    };
}
