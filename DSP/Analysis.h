#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include "Fourier.h"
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
        uint64_t frames = 0, transforms = 0;
    };

    struct AttackEnvelope
    {
        float fast = 0, slow = 0, mask = 0;

        float update(float x, float rise, float average, float release, float flux = 0) noexcept
        {
            const float amplitude = std::abs(x);
            fast += rise * (amplitude - fast);
            slow += average * (amplitude - slow);
            const float edge = fast > 1.e-5f ? (fast - slow) / (fast + 1.e-9f) : 0.0f;
            const float local = std::clamp((edge - 0.16f) * 1.5f, 0.0f, 1.0f);
            const float wanted = std::max(local, std::clamp((flux - 0.1f) * 1.4f, 0.0f, 1.0f));
            mask = std::max(wanted, mask + release * (wanted - mask));
            // Una coda esponenziale su un segnale stazionario può restare
            // subnormale indefinitamente negli host senza FTZ/DAZ.
            if (mask < 1.e-29f) mask = 0;
            return mask;
        }
    };

    struct BandAnalysis : AttackEnvelope
    {
        float transient = 0, sustained = 0;
        float midPower = 0, sidePower = 0, need = 1;
    };

    // FFT radix-2 in-place. Finestra, permutazione e rotazioni sono pronte
    // prima del primo blocco. Nessun campione futuro entra nell'analisi.
    class SpectrumAnalyser
    {
        static constexpr int n = AnalysisSettings::fftSize;

    public:
        void prepare(const AnalysisSettings& settings)
        {
            split = std::clamp(int(std::ceil(n * settings.splitHz / settings.sampleRate)), 1, n / 2);
            fft.prepare();
            spectrum = {};
            reset();
        }

        // I campioni vecchi saranno tutti sovrascritti prima della prima FFT.
        void reset() noexcept
        {
            cursor = nonzero = 0;
            remaining = n;
            hasPrevious = false;
            previousWasSilent = true;
            clearReading();
        }

        void push(float sample, bool needed = true) noexcept
        {
            ring[cursor] = sample;
            cursor = (cursor + 1) % n;
            nonzero = sample != 0 ? n : std::max(0, nonzero - 1);
            if (--remaining != 0)
                return;
            remaining = AnalysisSettings::hop;
            ++spectrum.frames;
            if (! needed || nonzero == 0)
            {
                clearReading();
                // Il silenzio è uno spettro valido. Una finestra saltata per
                // i parametri inattivi non è una misura del flusso.
                hasPrevious = needed;
                previousWasSilent = true;
                return;
            }
            fft.analyse(ring, cursor);
            ++spectrum.transforms;

            std::array<float, 2> sum {}, rise {};
            float peak = 0;
            spectrum.energy = {};
            for (int i = 1; i <= n / 2; ++i)
            {
                const size_t band = i < split ? 0 : 1;
                const auto power = fft.power(i);
                const auto magnitude = std::sqrt(power);
                spectrum.energy[band] += power;
                peak = std::max(peak, power);
                sum[band] += magnitude;
                rise[band] += std::max(0.0f, magnitude - (previousWasSilent ? 0.0f : previous[i]));
                previous[i] = magnitude;
            }
            for (size_t b = 0; b < 2; ++b)
                spectrum.flux[b] = hasPrevious && spectrum.energy[b] > 0.002f
                    ? rise[b] / (sum[b] + 1.e-10f) : 0.0f;

            const float total = spectrum.energy[0] + spectrum.energy[1];
            const float onset = (rise[0] + rise[1]) / (sum[0] + sum[1] + 1.e-10f);
            spectrum.source = total < 0.002f ? SourceKind::quiet
                : hasPrevious && onset > 0.38f ? SourceKind::attack
                : peak > 0.18f * total ? SourceKind::tonal : SourceKind::broad;
            previousWasSilent = false;
            hasPrevious = true;
        }

        const Spectrum& get() const noexcept { return spectrum; }

    private:
        void clearReading() noexcept
        {
            spectrum.energy = {};
            spectrum.flux = {};
            spectrum.source = SourceKind::quiet;
        }
        Fourier<n> fft;
        std::array<float, n> ring {};
        std::array<float, n / 2 + 1> previous {};
        int cursor = 0, remaining = n, split = 20, nonzero = 0;
        bool hasPrevious = false, previousWasSilent = true;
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

        void reset() noexcept
        {
            for (auto& f : low) f.z1 = f.z2 = 0;
            for (auto& f : high) f.z1 = f.z2 = 0;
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
            stereoInput = false;
            bands = {};
            spatial = {};
            fast = s.follow(s.fastMs);
            slow = s.follow(s.slowMs);
            release = s.follow(s.releaseMs);
            adaptation = s.follow(40);
        }

        void reset() noexcept
        {
            fft.reset();
            spatial = {};
            resetBands();
        }

        void resetBands() noexcept
        {
            midSplit.reset();
            sideSplit.reset();
            stereoInput = false;
            bands = {};
        }

        // La sorgente puntiforme viene elaborata a banda intera. Durante
        // la dissolvenza il ramo stereo alimenta già la finestra FFT.
        float spatialAttack(float mid, bool spatialOnly, bool automatic) noexcept
        {
            if (spatialOnly) fft.push(mid, automatic);
            return spatial.update(mid, fast, slow, release);
        }

        void resetSpatial() noexcept { spatial = {}; }

        std::array<float, 2> process(float mid, float originalSide, float preserve,
                                     bool needSpectrum = true) noexcept
        {
            const auto body = midSplit.process(mid);
            // Una sorgente mono ha entrambi gli stati del crossover Side nulli.
            // Dopo il primo campione stereo conserva anche la coda dei filtri.
            stereoInput = stereoInput || originalSide != 0;
            const auto existing = stereoInput ? sideSplit.process(originalSide) : std::array<float, 2> {};
            const auto& spectrum = fft.get();
            std::array<float, 2> allowed {};
            for (size_t b = 0; b < 2; ++b)
            {
                auto& band = bands[b];
                band.update(body[b], fast, slow, release, spectrum.flux[b]);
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
            fft.push(mid, needSpectrum);
            return allowed;
        }

        const Spectrum& spectrum() const noexcept { return fft.get(); }
        const BandAnalysis& band(size_t index) const noexcept { return bands[index]; }

    private:
        SpectrumAnalyser fft;
        Crossover midSplit, sideSplit;
        bool stereoInput = false;
        std::array<BandAnalysis, 2> bands {};
        AttackEnvelope spatial;
        float fast = 0, slow = 0, release = 0, adaptation = 0;
    };
}
