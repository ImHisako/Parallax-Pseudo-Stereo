#include "DSP/PseudoStereo.h"
#include <iostream>
#include <stdexcept>

namespace
{
    constexpr int n = parallax::AnalysisSettings::fftSize;
    constexpr double pi = 3.141592653589793;

    void require(bool ok, const char* message)
    {
        if (! ok) throw std::runtime_error(message);
    }

    void compareDft()
    {
        parallax::Fourier<n> fft;
        fft.prepare();
        std::array<float, n> data {};
        for (int i = 0; i < n; ++i)
            data[i] = float(0.13 * std::cos(2 * pi * 13 * i / n)
                          + 0.21 * std::sin(2 * pi * 61.2 * i / n)
                          + 0.10 * std::cos(pi * i) + (i % 23) * 0.01);
        for (int cursor : { 0, 127, 384 })
        {
            fft.analyse(data, cursor);
            for (int k = 0; k <= n / 2; ++k)
            {
                double x = 0, y = 0;
                for (int j = 0; j < n; ++j)
                {
                    const double v = data[(cursor + j) % n] * (0.5 - 0.5 * std::cos(2 * pi * j / n));
                    x += v * std::cos(2 * pi * j * k / n);
                    y -= v * std::sin(2 * pi * j * k / n);
                }
                const auto expected = std::sqrt(x * x + y * y);
                require(std::abs(std::sqrt(fft.power(k)) - expected) < 0.00005, "Errore FFT rispetto a DFT");
            }
        }
        std::cout << (fft.simd ? "SSE2" : "Scalare") << " verificato su tutti i bin\n";
    }

    void silenceAndRestart()
    {
        parallax::PseudoStereo stereo;
        stereo.prepare(48000);
        parallax::Controls c;
        c.motion = c.lowMotion = c.depth = 1;
        const auto& spectrum = stereo.getAnalysis().spectrum();
        for (int i = 0; i < 2048; ++i)
            stereo.process({ 0, 0 }, c, false);
        require(spectrum.frames == 13 && spectrum.transforms == 0, "FFT eseguita sul silenzio");
        c.transientPreserve = 0;
        for (int i = 0; i < 1024; ++i)
            stereo.process({ 0.2f, 0.2f }, c, false);
        require(spectrum.transforms == 0, "FFT senza utilizzatori");
        c.autoMode = 1;
        for (int i = 0; i < 128; ++i)
            stereo.process({ 0.2f, 0.2f }, c, false);
        require(spectrum.transforms == 1 && spectrum.flux[0] == 0, "Auto o riavvio del flusso");
        c.autoMode = 0;
        c.transientPreserve = 1;
        for (int i = 0; i < 1024; ++i)
            stereo.process({ 0.1f, 0.1f }, c, false);
        require(spectrum.transforms == 9, "FFT protezione attacchi assente");
        for (int i = 0; i < 512; ++i)
            stereo.process({ 0.15f, 0.15f }, c, true);
        const auto transforms = spectrum.transforms;
        for (int i = 0; i < 4096; ++i)
        {
            const auto v = stereo.process({ 1.15f, -0.5f }, c, true);
            require(v.left == 1.15f && v.right == -0.5f, "Bypass non trasparente");
        }
        require(spectrum.transforms == transforms, "FFT accesa in bypass completo");
        for (int i = 0; i < 4096; ++i)
        {
            const auto v = stereo.process({ 0, 0 }, c, false);
            require(v.left == 0 && v.right == 0, "Coda obsoleta al rientro dal bypass");
        }
        require(spectrum.transforms == transforms, "Dati precedenti al bypass nella FFT");
        for (int i = 0; i < n; ++i)
            stereo.process({ 0.2f, 0.2f }, c, false);
        require(spectrum.transforms == transforms + 4, "Analisi non ripresa");
    }
}

int main()
{
    try
    {
        compareDft();
        silenceAndRestart();
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
