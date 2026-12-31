// Profilo degli stessi blocchi su una o venti istanze JUCE. La variante
// PARALLAX_CORE_ONLY consente di ripetere la misura sul solo DSP senza host.
#if defined(PARALLAX_CORE_ONLY)
 #include "DSP/PseudoStereo.h"
#else
 #include "Source/PluginProcessor.h"
#endif
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace
{
    constexpr int rate = 48000, frames = 128, blocksPerSecond = rate / frames;
    constexpr double deadline = frames * 1.e6 / rate;
    using Clock = std::chrono::steady_clock;
    using Block = std::array<float, frames>;

    class Track
    {
    public:
        void prepare(int mode)
        {
            const bool scene = mode >= 7;
            spatial = mode == 3 || mode == 4 || scene;
           #if defined(PARALLAX_CORE_ONLY)
            processor.prepare(rate);
            c.width = 1.45f;
            c.motion = 0.48f;
            c.depth = 0.64f;
            c.rateHz = 0.16f;
            c.character = { 0, 0, 1 };
            c.bassMonoHz = 135;
            c.transientPreserve = 0.42f;
            c.lowMotion = 0.18f;
            c.humanize = 0.32f;
            c.spatial = mode == 3 || mode == 4 ? 1 : 0;
            c.orbit = c.vertical = mode == 3 ? 1 : 0;
            c.ambisonic = mode == 4 ? 1 : 0;
            c.neuralStereo = c.artifactGuard = c.autoMode = mode == 5 || mode == 6 ? 1 : 0;
            if (scene)
            {
                auto& s = c.scene;
                s.enabled = s.objects = s.reactive = s.guard = 1;
                s.path = 3;
                if (mode == 9)
                {
                    s.multi = parallax::Ensemble::chaos;
                    s.voices = 8;
                }
                if (mode == 8) s.rotation = parallax::Rotation::vortex;
                s.copies = {{ {65,-12,1.3f,0.34f,19,-3}, {-62,23,1.5f,0.30f,32,4}, {142,10,2.4f,0.23f,175,0,0.13f},
                              {-145,-15,1.6f,0.31f,47,0,-0.18f}, {-15,33,1.1f,0.27f,56,0,0.23f},
                              {110,-26,1.8f,0.28f,67,0,-0.28f}, {-100,6,2.1f,0.25f,78,0,0.31f},
                              {28,17,1.4f,0.26f,91,0,-0.12f} }};
            }
            c.liveMode = mode == 6 ? 1 : 0;
           #else
            processor.setCurrentProgram(4);
            processor.parameters.getParameter("spatialMode")->setValueNotifyingHost(spatial && ! scene ? mode * 0.25f : 0);
            if (scene)
            {
                for (auto id : { "sceneOn", "voiceMotion", "objectEngine", "smartGuard" })
                    processor.parameters.getParameter(id)->setValueNotifyingHost(1);
                processor.parameters.getParameter("scenePath")->setValueNotifyingHost(0.6f);
                if (mode == 9)
                {
                    processor.parameters.getParameter("multiMode")->setValueNotifyingHost(1);
                    processor.parameters.getParameter("multiCount")->setValueNotifyingHost(1);
                }
                if (mode == 8) processor.parameters.getParameter("rotationMode")->setValueNotifyingHost(1);
            }
            if (mode == 5 || mode == 6)
            {
                for (auto id : { "neuralStereo", "artifactGuard", "autoMode" })
                    processor.parameters.getParameter(id)->setValueNotifyingHost(1);
                processor.parameters.getParameter("liveMode")->setValueNotifyingHost(mode == 6 ? 1 : 0);
            }
            processor.setRateAndBufferSizeDetails(rate, frames);
            processor.prepareToPlay(rate, frames);
            if (processor.getLatencySamples() != 0 || (mode == 0 && processor.getCurrentProgram() != 4))
                throw std::runtime_error("Configurazione del profilo errata");
           #endif
        }

        void fill(const Block& src)
        {
           #if defined(PARALLAX_CORE_ONLY)
            left = right = src;
           #else
            audio.copyFrom(0, 0, src.data(), frames);
            audio.copyFrom(1, 0, src.data(), frames);
           #endif
        }

        void process(bool bypass)
        {
           #if defined(PARALLAX_CORE_ONLY)
            processor.processBlock(left.data(), right.data(), right.data(), frames, c, bypass);
           #else
            if (bypass) processor.processBlockBypassed(audio, midi);
            else processor.processBlock(audio, midi);
           #endif
        }

        double validate(const Block& src, bool bypass) const
        {
           #if !defined(PARALLAX_CORE_ONLY)
            const auto* left = audio.getReadPointer(0);
            const auto* right = audio.getReadPointer(1);
           #endif
            double sidePower = 0, midPower = 0, inputPower = 0;
            for (int i = 0; i < frames; ++i)
            {
                const auto l = left[i], r = right[i];
                if (! std::isfinite(l) || ! std::isfinite(r) || std::abs(l) > 1 || std::abs(r) > 1
                    || (! spatial && std::abs(0.5f * (l + r) - src[i]) > 1.e-6f)
                    || (bypass && (l != src[i] || r != src[i])))
                    throw std::runtime_error("Uscita audio fuori tolleranza durante il profilo");
                sidePower += (l - r) * (l - r);
                midPower += 0.25 * (l + r) * (l + r);
                inputPower += src[i] * src[i];
            }
            if (spatial && std::abs(10 * std::log10(midPower / inputPower)) > 0.5)
                throw std::runtime_error("Somma mono fuori tolleranza durante il profilo");
            return sidePower;
        }

    private:
        bool spatial = false;
       #if defined(PARALLAX_CORE_ONLY)
        parallax::PseudoStereo processor;
        parallax::Controls c;
        Block left {}, right {};
       #else
        ParallaxProcessor processor;
        juce::AudioBuffer<float> audio { 2, frames };
        juce::MidiBuffer midi;
       #endif
    };

    double micros(Clock::duration d)
    {
        return std::chrono::duration<double, std::micro>(d).count();
    }

    void profile(int tracks, bool bypass, int mode)
    {
        const int seconds = bypass ? 5 : 60;
        const int warmup = (bypass ? 1 : 10) * blocksPerSecond;
        const int cycles = seconds * blocksPerSecond;
        auto instances = std::make_unique<Track[]>(size_t(tracks));
        for (int k = 0; k < tracks; ++k)
            instances[k].prepare(mode);

        // Un secondo di toni e rumore ripetibile, preparato fuori dalla misura.
        std::vector<Block> signal(blocksPerSecond);
        uint32_t seed = 1;
        for (int i = 0; i < rate; ++i)
        {
            seed = 1664525u * seed + 1013904223u;
            const auto t = i * 6.283185307179586 / rate;
            signal[i / frames][i % frames] = float(0.11 * std::sin(997 * t) + 0.052 * std::sin(5011 * t)
                                                   + 0.04 * (double(seed) / 4294967296.0 - 0.5));
        }
        const auto source = [&](int block, int k) -> const Block&
        {
            return signal[(block + warmup + 13 * k) % blocksPerSecond];
        };

        std::vector<double> calls(size_t(cycles) * tracks), groups(size_t(cycles), 0.0);
        double energy = 0;
        for (int block = -warmup; block < cycles; ++block)
        {
            for (int k = 0; k < tracks; ++k)
                instances[k].fill(source(block, k));
            const auto begin = Clock::now();
            auto prev = begin;
            for (int k = 0; k < tracks; ++k)
            {
                instances[k].process(bypass);
                const auto now = Clock::now();
                if (block >= 0)
                    calls[size_t(block) * tracks + k] = micros(now - prev);
                prev = now;
            }
            if (block < 0) continue;
            groups[size_t(block)] = micros(prev - begin);
            for (int k = 0; k < tracks; ++k)
                energy += instances[k].validate(source(block, k), bypass);
        }
        if (! bypass && energy < 1.e-6)
            throw std::runtime_error("Effetto inattivo durante la misura");

        std::sort(calls.begin(), calls.end());
        std::sort(groups.begin(), groups.end());
        const double p99 = calls[(calls.size() * 99 - 1) / 100];
        const double group99 = groups[(groups.size() * 99 - 1) / 100];
        const auto overruns = groups.end() - std::upper_bound(groups.begin(), groups.end(), deadline);
        std::cout << std::fixed << std::setprecision(3)
                  << (bypass ? "bypass" : "active") << " tracks=" << tracks << " seconds=" << seconds
                  << " blocks=" << cycles << " calls=" << calls.size()
                  << " median_us=" << calls[calls.size() / 2] << " p99_us=" << p99
                  << " p99_pct=" << 100.0 * p99 / deadline
                  << " p999_us=" << calls[(calls.size() * 999 - 1) / 1000]
                  << " group_p99_us=" << group99 << " group_max_us=" << groups.back()
                  << " over_budget=" << overruns << " target_2pct=" << (p99 <= deadline * 0.02 ? "yes" : "no")
                  << '\n';
    }
}

int main(int argc, char** argv)
{
    try
    {
       #if defined(PARALLAX_CORE_ONLY)
        std::cout << "DSP";
       #else
        juce::ScopedJuceInitialiser_GUI gui;
        std::cout << "JUCE " << juce::SystemStats::getCpuModel().toStdString() << " / "
                  << juce::SystemStats::getOperatingSystemName().toStdString();
       #endif
        const std::string_view option = argc > 1 ? argv[1] : "";
        const int mode = option == "--8d" ? 3 : option == "--ambisonics" ? 4
                       : option == "--neural" ? 5 : option == "--live" ? 6 : option == "--scene" ? 7
                       : option == "--vortex" ? 8 : option == "--multi" ? 9 : 0;
        if (argc > 2 || (argc > 1 && mode == 0))
            throw std::runtime_error("ParallaxProfile [--8d|--ambisonics|--neural|--live|--scene|--vortex|--multi]");
        std::cout << " / 48000 Hz / 128 samples / Synth Pad " << option << " / editor closed / offline\n";
        profile(1, false, mode);
        profile(20, false, mode);
        profile(20, true, mode);
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
