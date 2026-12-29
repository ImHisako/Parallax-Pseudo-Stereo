#pragma once

#include "DSP/ParameterSmoothing.h"
#include "DSP/PseudoStereo.h"

class ParallaxProcessor final : public juce::AudioProcessor
{
public:
    ParallaxProcessor();

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.6; }
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    using AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlockBypassed;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    parallax::State parameters { *this, nullptr, "ParallaxState", parallax::makeLayout() };
    parallax::CorrelationReading meterReading() const noexcept
    {
        const auto value = meter.load(std::memory_order_relaxed);
        return { value, value >= -1.0f };
    }

private:
    void render(juce::AudioBuffer<float>&, bool bypassed);
    parallax::PseudoStereo stereo;
    parallax::ParameterSmoothing smoothing { parameters };
    static_assert(std::atomic<float>::is_always_lock_free);
    std::atomic<float> meter { -2.0f };
};
