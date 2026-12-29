#include "Source/PluginProcessor.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace
{
    namespace p = parallax;
    constexpr double pi = 3.141592653589793;

    void require(bool ok, const char* message)
    {
        if (! ok)
            throw std::runtime_error(message);
    }

    void set(ParallaxProcessor& plugin, const char* id, float value)
    {
        auto* param = plugin.parameters.getParameter(id);
        param->setValueNotifyingHost(param->convertTo0to1(value));
    }

    void prepare(ParallaxProcessor& plugin, int channels, int rate)
    {
        auto layout = plugin.getBusesLayout();
        layout.inputBuses.set(0, juce::AudioChannelSet::canonicalChannelSet(channels));
        require(plugin.setBusesLayout(layout), "Layout rifiutato");
        plugin.setRateAndBufferSizeDetails(rate, 1024);
        plugin.prepareToPlay(rate, 1024);
        require(plugin.getLatencySamples() == 0, "Latenza inattesa");
    }

    void validate(float l, float r)
    {
        require(std::isfinite(l) && std::isfinite(r), "Campione non finito");
        require(std::abs(l) <= 1 && std::abs(r) <= 1, "Picco oltre il fondo scala");
    }

    void impulseAndMix(int rate)
    {
        ParallaxProcessor plugin;
        juce::MidiBuffer midi;
        const auto run = [&](float mix, float width, int inputs)
        {
            set(plugin, "mix", mix);
            set(plugin, "width", width);
            prepare(plugin, inputs, rate);
            juce::AudioBuffer<float> buffer(2, 1024);
            buffer.clear();
            buffer.setSample(0, 0, 0.25f);
            if (inputs == 2)
                buffer.setSample(1, 0, 0.25f);
            plugin.processBlock(buffer, midi);
            std::vector<float> side;
            for (int i = 0; i < 1024; ++i)
            {
                const auto l = buffer.getSample(0, i), r = buffer.getSample(1, i);
                validate(l, r);
                require(std::abs(0.5f * (l + r) - (i == 0 ? 0.25f : 0.0f)) < 1e-6f,
                        "Il centro dell'impulso e' ritardato o alterato");
                side.push_back(0.5f * (l - r));
            }
            return side;
        };
        auto full = run(100, 100, 1);
        require(std::abs(full.front()) > 0.001f, "Nessuna apertura sul primo campione");
        require(full == run(100, 100, 2), "Mono e doppio mono diversi");
        auto half = run(50, 100, 1), wide = run(100, 200, 1);
        auto noMix = run(0, 100, 1), noWidth = run(100, 0, 1);
        for (size_t i = 0; i < full.size(); ++i)
        {
            require(std::abs(half[i] - full[i] / 2) < 1e-6f, "Mix non lineare");
            require(std::abs(wide[i] - full[i] * 2) < 1e-6f, "Width non lineare");
            require(noMix[i] == 0 && noWidth[i] == 0, "Dry alterato");
        }
    }

    std::vector<p::Stereo> automate(int rate, int blockSize)
    {
        ParallaxProcessor plugin;
        prepare(plugin, 2, rate);
        juce::MidiBuffer midi;
        std::vector<p::Stereo> output;
        const int interval = rate / 20;
        float maxJump = 0;
        for (int start = 0; start < rate;)
        {
            const int section = start / interval;
            if (start % interval == 0)
            {
                set(plugin, "width", section % 2 == 0 ? 200 : 20);
                set(plugin, "mix", section % 3 == 2 ? 0 : 100);
                set(plugin, "character", float(section % 3));
                set(plugin, "bassMono", section % 2 == 0 ? 500 : 20);
                set(plugin, "motion", 100);
                set(plugin, "depth", 100);
                set(plugin, "lowMotion", 100);
                set(plugin, "humanize", 80);
                set(plugin, "shape", float(section % 5));
                set(plugin, "rate", 10);
                set(plugin, "phaseOffset", float((section * 37) % 360));
                set(plugin, "oneShot", section % 4 == 2 ? 1 : 0);
                set(plugin, "monoCheck", section % 3 == 2 ? 1 : 0);
            }
            const int n = std::min({ blockSize, (section + 1) * interval - start, rate - start });
            juce::AudioBuffer<float> buffer(2, n);
            for (int i = 0; i < n; ++i)
            {
                buffer.setSample(0, i, 0.1f * float(std::sin(2 * pi * 997 * (start + i) / rate)));
                buffer.setSample(1, i, 0.1f * float(std::sin(2 * pi * 701 * (start + i) / rate)));
            }
            const auto dry = buffer;
            const bool bypass = section % 4 == 3;
            if (bypass)
                plugin.processBlockBypassed(buffer, midi);
            else
                plugin.processBlock(buffer, midi);
            for (int i = 0; i < n; ++i)
            {
                const float l = buffer.getSample(0, i), r = buffer.getSample(1, i);
                validate(l, r);
                const auto a = dry.getSample(0, i), b = dry.getSample(1, i);
                require(std::abs(l + r - a - b) < 1e-6f, "Somma alterata in automazione");
                if (bypass && (start + i) % interval > rate / 50)
                    require(l == a && r == b, "Bypass incompleto");
                if (! output.empty())
                    maxJump = std::max({ maxJump, std::abs(l - output.back().left),
                                         std::abs(r - output.back().right) });
                output.push_back({ l, r });
            }
            start += n;
        }
        std::cout << "Hz " << rate << ", blocco " << blockSize << ", salto massimo " << maxJump << '\n';
        require(maxJump < 0.05f, "Discontinuita' in automazione");
        return output;
    }

    void stress(int rate)
    {
        ParallaxProcessor plugin;
        set(plugin, "width", 200);
        set(plugin, "character", 2);
        set(plugin, "motion", 100);
        set(plugin, "depth", 100);
        set(plugin, "lowMotion", 100);
        set(plugin, "rate", 10);
        set(plugin, "shape", 2);
        prepare(plugin, 1, rate);
        juce::MidiBuffer midi;
        double sidePower = 0, midPower = 0;
        for (int block = 0; block < 600; ++block)
        {
            if (block == 400)
                set(plugin, "outputGain", 12);
            juce::AudioBuffer<float> buffer(2, 512);
            for (int i = 0; i < 512; ++i)
            {
                const auto x = block < 400 ? 0.2f * float(std::sin(2 * pi * 60 * (block * 512 + i) / rate))
                                           : (i % 7 < 3 ? 1.0f : -1.0f);
                buffer.setSample(0, i, x);
            }
            plugin.processBlock(buffer, midi);
            for (int i = 0; i < 512; ++i)
            {
                const auto l = buffer.getSample(0, i), r = buffer.getSample(1, i);
                validate(l, r);
                if (block >= 200 && block < 400)
                {
                    sidePower += (l - r) * (l - r);
                    midPower += (l + r) * (l + r);
                }
            }
        }
        std::cout << "60 Hz S/M " << 10 * std::log10(sidePower / midPower) << " dB\n";
        require(midPower > 0 && sidePower < midPower * 0.001, "Side a 60 Hz oltre -30 dB");
        prepare(plugin, 2, rate);
        juce::AudioBuffer<float> silent(2, 512);
        silent.clear();
        plugin.processBlock(silent, midi);
        require(silent.getMagnitude(0, 512) == 0, "Coda residua dopo prepareToPlay");
    }

    void monitor(int rate)
    {
        ParallaxProcessor plugin;
        prepare(plugin, 2, rate);
        juce::MidiBuffer midi;
        require(! plugin.meterReading().valid, "Meter valido senza dati");
        set(plugin, "monoCheck", 1);
        juce::AudioBuffer<float> block(2, 128);
        for (int start = 0; start < rate / 8; start += 128)
        {
            for (int i = 0; i < 128; ++i)
            {
                const float v = 0.1f * float(std::sin(2 * pi * 1000 * (start + i) / rate));
                block.setSample(0, i, v);
                block.setSample(1, i, -v);
            }
            plugin.processBlock(block, midi);
            if (start >= rate / 50)
                require(block.getMagnitude(0, 128) == 0, "Mono Check non cancella L=-R");
        }
        const auto reading = plugin.meterReading();
        require(reading.valid && reading.value < -0.999f, "Il meter misura dopo Mono Check");
        for (int i = 0; i < rate / 8; i += 128)
        {
            block.clear();
            plugin.processBlock(block, midi);
        }
        require(! plugin.meterReading().valid, "Il meter interpreta il silenzio come correlazione");
    }
}

int main()
{
    try
    {
        juce::ScopedJuceInitialiser_GUI gui;
        for (const int rate : { 44100, 48000, 96000 })
        {
            impulseAndMix(rate);
            const auto a = automate(rate, 31);
            const auto b = automate(rate, 512);
            for (size_t i = 0; i < a.size(); ++i)
                require(a[i].left == b[i].left && a[i].right == b[i].right,
                        "L'uscita cambia con la dimensione del blocco");
            stress(rate);
            monitor(rate);
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
