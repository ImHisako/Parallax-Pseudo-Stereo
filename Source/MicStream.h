#pragma once
#include "PluginProcessor.h"
#include <juce_audio_devices/juce_audio_devices.h>
#include <algorithm>
#include <atomic>
#include <cmath>

namespace parallax
{
    class MicStream final : public juce::AudioIODeviceCallback
    {
    public:
        static constexpr int sampleRate = 48000;
        enum class Mode { local, bridge };

        MicStream()
        {
            auto patch = processor.bank.capture();
            patch[fullAutoPan] = 1;
            patch[outputGain] = -6.1f;
            processor.bank.apply(patch, false);
        }

        static bool isParallax(const juce::String& name)
        {
            return name == "Parallax Send" || name == "Parallax Stereo Mic"
                || name.endsWith(" (Parallax Stereo Mic)") || name.endsWith(" (Parallax Send)");
        }

        // Una sola uscita dedicata. L'assenza del driver non abilita gli altoparlanti.
        static juce::String destination(const juce::StringArray& outputs)
        {
            juce::String found;
            for (const auto& name : outputs)
                if (isParallax(name))
                {
                    if (found.isNotEmpty()) return {};
                    found = name;
                }
            return found;
        }

        // La modalità appartiene alla sessione WASAPI. Si sceglie prima di
        // avviare il callback e resta indipendente dai parametri del plugin.
        bool prepare(int frames, Mode selected = Mode::local)
        {
            if (frames <= 0 || active()) return false;
            mode = selected;
            bridgePeak.store(0, std::memory_order_relaxed);
            if (mode == Mode::bridge) return true;
            auto layout = processor.getBusesLayout();
            layout.inputBuses.set(0, juce::AudioChannelSet::mono());
            if (! processor.setBusesLayout(layout)) return false;
            processor.setRateAndBufferSizeDetails(sampleRate, frames);
            processor.prepareToPlay(sampleRate, frames);
            return true;
        }

        void audioDeviceAboutToStart(juce::AudioIODevice* device) override
        {
            ready.store(device && device->getCurrentSampleRate() == sampleRate
                        && device->getActiveInputChannels() == juce::BigInteger(1)
                        && device->getActiveOutputChannels() == juce::BigInteger(3));
        }

        void audioDeviceStopped() override { ready.store(false); }
        void audioDeviceError(const juce::String&) override { ready.store(false); }
        bool active() const noexcept { return ready.load(); }
        float takeBridgePeak() noexcept { return bridgePeak.exchange(0, std::memory_order_relaxed); }

        void audioDeviceIOCallbackWithContext(const float* const* inputs, int inCount,
                                              float* const* outputs, int outCount, int frames,
                                              const juce::AudioIODeviceCallbackContext&) override
        {
            if (frames <= 0 || ! outputs) return;
            if (! active() || ! inputs || inCount != 1 || ! inputs[0] || outCount != 2
                || ! outputs[0] || ! outputs[1])
            {
                for (int i = 0; i < outCount; ++i)
                    if (outputs[i]) juce::FloatVectorOperations::clear(outputs[i], frames);
                return;
            }
            render(inputs[0], outputs, frames);
        }

        void render(const float* input, float* const* output, int frames)
        {
            if (mode == Mode::bridge)
            {
                // Parallax Send riceve il mono su entrambi i canali. Non usare
                // il bypass con rampa del plugin né il guadagno del preset voce.
                float peak = 0;
                for (int i = 0; i < frames; ++i)
                {
                    const float x = input[i];
                    const float sample = std::isnormal(x) ? std::clamp(x, -1.0f, 1.0f) : 0.0f;
                    output[0][i] = sample;
                    output[1][i] = sample;
                    peak = std::max(peak, std::abs(sample));
                }
                // Un solo produttore. La GUI può solo azzerare il picco.
                auto previous = bridgePeak.load(std::memory_order_relaxed);
                if (peak > previous && ! bridgePeak.compare_exchange_strong(previous, peak, std::memory_order_relaxed))
                    bridgePeak.store(peak, std::memory_order_relaxed);
                return;
            }
            // Vista sui due buffer di WASAPI. Il processore legge il solo bus mono.
            juce::AudioBuffer<float> block(output, 2, frames);
            block.copyFrom(0, 0, input, frames);
            processor.processBlock(block, midi);
        }

        ParallaxProcessor processor;

    private:
        static_assert(std::atomic<float>::is_always_lock_free);
        std::atomic<float> bridgePeak { 0 };
        Mode mode = Mode::local;
        juce::MidiBuffer midi;
        std::atomic<bool> ready { false };
    };
}
