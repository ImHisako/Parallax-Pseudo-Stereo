#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>

namespace parallax
{
    struct AnalysisSettings
    {
        static constexpr int fftSize = 512, hop = 128;
        double sampleRate = 48000;
        float splitHz = 1800, fastMs = 1, slowMs = 25, releaseMs = 30;
        float follow(float ms) const noexcept
        {
            return float(-std::expm1(-1000.0 / (ms * sampleRate)));
        }
    };

    enum class SourceKind { quiet, attack, tonal, broad };

    struct Spectrum
    {
        std::array<float, 2> flux {}, energy {};
        SourceKind source = SourceKind::quiet;
        uint64_t frames = 0;
    };

    struct BandAnalysis
    {
        float fast = 0, slow = 0, mask = 0, transient = 0, sustained = 0;
        float midPower = 0, sidePower = 0, need = 1;
    };

    // FFT radix-2 in-place. Finestra, permutazione e rotazioni sono pronte
    // prima del primo blocco. Nessun campione futuro entra nell'analisi.
    class SpectrumAnalyser
    {
        static constexpr int n = AnalysisSettings::fftSize;
        using Complex = std::complex<float>;

    public:
        void prepare(const AnalysisSettings& settings)
        {
            constexpr double twoPi = 6.283185307179586;
            split = std::clamp(int(std::ceil(n * settings.splitHz / settings.sampleRate)), 1, n / 2);
            ring.fill(0);
            previous.fill(0);
            spectrum = {};
            cursor = 0;
            remaining = n;
            for (int i = 0; i < n; ++i)
            {
                window[i] = float(0.5 - 0.5 * std::cos(twoPi * i / n));
                int reversed = 0;
                for (int k = 1; k < n; k <<= 1)
                    reversed = (reversed << 1) | ((i & k) != 0 ? 1 : 0);
                permutation[i] = reversed;
                if (i < n / 2)
                    rotations[i] = std::polar(1.0f, float(-twoPi * i / n));
            }
        }

        void push(float sample) noexcept
        {
            ring[cursor] = sample;
            cursor = (cursor + 1) % n;
            if (--remaining != 0)
                return;
            remaining = AnalysisSettings::hop;
            for (int i = 0; i < n; ++i)
                work[permutation[i]] = ring[(cursor + i) % n] * window[i];

            for (int size = 2; size <= n; size *= 2)
            {
                const int half = size / 2;
                for (int start = 0; start < n; start += size)
                    for (int j = 0; j < half; ++j)
                    {
                        const auto even = work[start + j];
                        const auto odd = work[start + j + half] * rotations[j * (n / size)];
                        work[start + j] = even + odd;
                        work[start + j + half] = even - odd;
                    }
            }

            std::array<float, 2> sum {}, rise {};
            float peak = 0;
            spectrum.energy = {};
            for (int i = 1; i <= n / 2; ++i)
            {
                const size_t band = i < split ? 0 : 1;
                const auto power = std::norm(work[i]);
                const auto magnitude = std::sqrt(power);
                spectrum.energy[band] += power;
                peak = std::max(peak, power);
                sum[band] += magnitude;
                rise[band] += std::max(0.0f, magnitude - previous[i]);
                previous[i] = magnitude;
            }
            for (size_t b = 0; b < 2; ++b)
                spectrum.flux[b] = spectrum.frames > 0 && spectrum.energy[b] > 0.002f
                    ? rise[b] / (sum[b] + 1.e-10f) : 0.0f;

            const float total = spectrum.energy[0] + spectrum.energy[1];
            const float onset = (rise[0] + rise[1]) / (sum[0] + sum[1] + 1.e-10f);
            spectrum.source = total < 0.002f ? SourceKind::quiet
                : spectrum.frames > 0 && onset > 0.38f ? SourceKind::attack
                : peak > 0.18f * total ? SourceKind::tonal : SourceKind::broad;
            ++spectrum.frames;
        }

        const Spectrum& get() const noexcept { return spectrum; }

    private:
        std::array<float, n> ring {}, window {};
        std::array<float, n / 2 + 1> previous {};
        std::array<int, n> permutation {};
        std::array<Complex, n> work {};
        std::array<Complex, n / 2> rotations {};
        int cursor = 0, remaining = n, split = 20;
        Spectrum spectrum;
    };

    // Linkwitz-Riley del quarto ordine. La somma dei rami ruota la fase,
    // perciò il crossover viene usato esclusivamente per creare il Side.
    class Crossover
    {
        struct Biquad
        {
            double b0 = 0, b1 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
            double process(double x) noexcept
            {
                const double y = b0 * x + z1;
                z1 = b1 * x - a1 * y + z2;
                z2 = b0 * x - a2 * y;
                return y;
            }
        };

    public:
        void prepare(const AnalysisSettings& s)
        {
            const double k = std::tan(3.141592653589793 * std::min(0.45, s.splitHz / s.sampleRate));
            const double norm = 1.0 / (1.0 + std::sqrt(2.0) * k + k * k);
            const double a1 = 2.0 * (k * k - 1.0) * norm;
            const double a2 = (1.0 - std::sqrt(2.0) * k + k * k) * norm;
            low.fill({ k * k * norm, 2 * k * k * norm, a1, a2 });
            high.fill({ norm, -2 * norm, a1, a2 });
        }

        std::array<float, 2> process(float sample) noexcept
        {
            return { float(low[1].process(low[0].process(sample))),
                     float(high[1].process(high[0].process(sample))) };
        }

    private:
        std::array<Biquad, 2> low, high;
    };

    class Analysis
    {
    public:
        void prepare(const AnalysisSettings& s)
        {
            fft.prepare(s);
            midSplit.prepare(s);
            sideSplit.prepare(s);
            bands = {};
            fast = s.follow(s.fastMs);
            slow = s.follow(s.slowMs);
            release = s.follow(s.releaseMs);
            adaptation = s.follow(40);
        }

        std::array<float, 2> process(float mid, float originalSide, float preserve) noexcept
        {
            const auto body = midSplit.process(mid);
            const auto existing = sideSplit.process(originalSide);
            const auto& spectrum = fft.get();
            std::array<float, 2> allowed {};
            for (size_t b = 0; b < 2; ++b)
            {
                auto& band = bands[b];
                const float amplitude = std::abs(body[b]);
                band.fast += fast * (amplitude - band.fast);
                band.slow += slow * (amplitude - band.slow);
                const float edge = band.fast > 1.e-5f
                    ? (band.fast - band.slow) / (band.fast + 1.e-9f) : 0.0f;
                const float local = std::clamp((edge - 0.16f) * 1.5f, 0.0f, 1.0f);
                const float flux = std::clamp((spectrum.flux[b] - 0.1f) * 1.4f, 0.0f, 1.0f);
                const float wanted = std::max(local, flux);
                band.mask = std::max(wanted, band.mask + release * (wanted - band.mask));
                band.transient = body[b] * band.mask;
                band.sustained = body[b] - band.transient;

                // Se la banda dispone già di una componente laterale, ridurre
                // solo l'aggiunta. Un fondo di rumore molto basso non apre il gate.
                band.midPower += slow * (body[b] * body[b] - band.midPower);
                band.sidePower += slow * (existing[b] * existing[b] - band.sidePower);
                float target = band.midPower / (band.midPower + 4 * band.sidePower + 1.e-9f);
                if (spectrum.source == SourceKind::attack)
                    target *= 1.0f - 0.35f * preserve;
                band.need += adaptation * (target - band.need);
                allowed[b] = band.need * (band.sustained + (1.0f - preserve) * band.transient);
            }
            // Il frame che termina qui sarà disponibile dal campione seguente.
            fft.push(mid);
            return allowed;
        }

        const Spectrum& spectrum() const noexcept { return fft.get(); }
        const BandAnalysis& band(size_t index) const noexcept { return bands[index]; }

    private:
        SpectrumAnalyser fft;
        Crossover midSplit, sideSplit;
        std::array<BandAnalysis, 2> bands {};
        float fast = 0, slow = 0, release = 0, adaptation = 0;
    };
}
