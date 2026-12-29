#include "Source/PluginProcessor.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <vector>

namespace
{
    constexpr int rate = 48000;
    constexpr int seconds = 2 * 60 * 60;
    constexpr int sizes[] { 1, 16, 63, 128, 257, 512, 97, 1024, 33, 64 };

    void set(ParallaxProcessor& instance, const char* id, float value)
    {
        auto* p = instance.parameters.getParameter(id);
        if (! p) throw std::runtime_error(id);
        p->setValueNotifyingHost(p->convertTo0to1(value));
    }

    void soak()
    {
        // Un secondo periodico. Le sinusoidi hanno un numero intero di cicli.
        std::vector<float> signal(rate);
        for (int i = 0; i < rate; ++i)
        {
            const auto time = 6.283185307179586 * i / rate;
            signal[size_t(i)] = float(0.09 * std::sin(277 * time) + 0.032 * std::sin(2203 * time));
        }

        ParallaxProcessor instance;
        instance.setCurrentProgram(4);
        instance.setRateAndBufferSizeDetails(rate, 128);
        instance.prepareToPlay(rate, 128);
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> memory(2, 1024);
        std::int64_t frames = 0, blocks = 0;
        int wetSeconds = 0, bypassSeconds = 0;
        float maxError = 0, peak = 0, jump = 0, prevL = 0, prevR = 0;
        // Nessun reset, playhead o editor durante le due ore di segnale.
        for (int second = 0; second < seconds; ++second)
        {
            const bool bypass = second % 13 == 7;
            set(instance, "width", float(40 + (second * 13) % 161));
            set(instance, "motion", float((second * 7) % 101));
            set(instance, "shape", float(second % 5));
            set(instance, "autoMode", float(second % 2));
            set(instance, "mix", float(45 + second % 56));
            set(instance, "bassMono", float(80 + second % 151));
            double sidePower = 0;
            for (int offset = 0; offset < rate;)
            {
                const auto n = std::min(rate - offset, sizes[blocks % std::size(sizes)]);
                juce::AudioBuffer<float> block(memory.getArrayOfWritePointers(), 2, n);
                const auto* src = signal.data() + offset;
                block.copyFrom(0, 0, src, n);
                block.copyFrom(1, 0, src, n);
                if (bypass) instance.processBlockBypassed(block, midi);
                else instance.processBlock(block, midi);
                const auto* left = block.getReadPointer(0);
                const auto* right = block.getReadPointer(1);
                for (int i = 0; i < n; ++i)
                {
                    const float l = left[i], r = right[i];
                    if (! std::isfinite(l) || ! std::isfinite(r))
                        throw std::runtime_error("Campione non finito");
                    maxError = std::max(maxError, std::abs(0.5f * (l + r) - src[i]));
                    peak = std::max({ peak, std::abs(l), std::abs(r) });
                    jump = std::max({ jump, std::abs(l - prevL), std::abs(r - prevR) });
                    prevL = l;
                    prevR = r;
                    if (offset + i >= 960)
                    {
                        sidePower += (l - r) * (l - r);
                        if (bypass && (l != src[i] || r != src[i]))
                            throw std::runtime_error("Bypass non trasparente");
                    }
                }
                frames += n;
                offset += n;
                ++blocks;
            }
            if (! bypass && sidePower < 1.e-6)
                throw std::runtime_error("Perdita della componente stereo");
            if (maxError > 1.e-6f || peak > 1 || jump > 0.15f || instance.getLatencySamples() != 0)
                throw std::runtime_error("Somma, livello, continuita' o latenza fuori tolleranza");
            if (bypass) ++bypassSeconds;
            else ++wetSeconds;
        }
        if (frames != std::int64_t(rate) * seconds || ! wetSeconds || ! bypassSeconds)
            throw std::runtime_error("Durata incompleta");
        std::cout << "SOAK_OK seconds=" << seconds << " frames=" << frames << " blocks=" << blocks
                  << " wet_s=" << wetSeconds << " bypass_s=" << bypassSeconds << " peak=" << peak
                  << " max_mid_error=" << maxError << " max_step=" << jump << '\n';
    }
}

int main()
{
    try
    {
        juce::ScopedJuceInitialiser_GUI gui;
        soak();
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
