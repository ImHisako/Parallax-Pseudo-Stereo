#pragma once
#include "PluginProcessor.h"
#include <juce_audio_devices/juce_audio_devices.h>

namespace parallax
{
    class MicStream final : public juce::AudioIODeviceCallback
    {
    public:
        static constexpr int sampleRate = 48000;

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

        bool prepare(int frames)
        {
            auto layout = processor.getBusesLayout();
            layout.inputBuses.set(0, juce::AudioChannelSet::mono());
            if (! processor.setBusesLayout(layout) || frames <= 0) return false;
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
            // Vista sui due buffer di WASAPI. Il processore legge il solo bus mono.
            juce::AudioBuffer<float> block(output, 2, frames);
            block.copyFrom(0, 0, input, frames);
            processor.processBlock(block, midi);
        }

        ParallaxProcessor processor;

    private:
        juce::MidiBuffer midi;
        std::atomic<bool> ready { false };
    };
}
