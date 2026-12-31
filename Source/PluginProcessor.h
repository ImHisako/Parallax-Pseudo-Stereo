#pragma once

#include "DSP/ParameterSmoothing.h"
#include "DSP/PseudoStereo.h"
#include "DSP/VoiceCalibration.h"
#include "MeterFeed.h"
#include "Performance.h"
#include "DSP/SpeakerBed.h"
#include "Presets/Bank.h"
#include <limits>

class ParallaxProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    ParallaxProcessor();
    ~ParallaxProcessor() override { stopTimer(); }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.6; }
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void prepareToPlay(double, int) override;
    void reset() override;
    void releaseResources() override {}
    using AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlockBypassed;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    int getNumPrograms() override { return parallax::Bank::programs; }
    int getCurrentProgram() override;
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override
    {
        return juce::isPositiveAndBelow(i, getNumPrograms()) ? bank.name(i) : juce::String();
    }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    parallax::State parameters { *this, nullptr, "ParallaxState", parallax::makeLayout() };
    parallax::Bank bank { parameters };
    parallax::Performance performance { bank };
    parallax::VoiceCalibration calibration;
    float inputTilt() const noexcept
    {
        const auto ratio = bandRatio.load(std::memory_order_relaxed);
        return ratio > 0 ? std::clamp(10.0f * std::log10(ratio), -12.0f, 12.0f) : 0;
    }
    parallax::MeterFeed& meters() noexcept { return *feed; }
    float inputRatio() const noexcept
    {
        const auto power = inputPowerRatio.load(std::memory_order_relaxed);
        return power > 0 ? 10.0f * std::log10(power) : std::numeric_limits<float>::quiet_NaN();
    }
    parallax::CorrelationReading meterReading() const noexcept
    {
        const auto value = meter.load(std::memory_order_relaxed);
        return { value, value >= -1.0f };
    }

private:
    void applyOpeningProgram();
    void timerCallback() override
    {
        if (started.load() || openingProgram.load() < 0)
            applyOpeningProgram();
    }
    std::atomic<int> openingProgram { -1 };
    std::atomic<bool> started { false };
    void render(juce::AudioBuffer<float>&, bool bypassed);
    parallax::PseudoStereo stereo;
    parallax::AmbisonicEncoder encoder;
    parallax::SpeakerBed bed;
    std::array<int, 10> channelMap {};
    std::atomic<float> bandRatio { 0 };
    std::unique_ptr<parallax::MeterFeed> feed = std::make_unique<parallax::MeterFeed>();
    parallax::ParameterSmoothing smoothing { parameters };
    static_assert(std::atomic<float>::is_always_lock_free);
    static_assert(std::atomic<int>::is_always_lock_free);
    static_assert(std::atomic<juce::AudioPlayHead*>::is_always_lock_free);
    std::atomic<float> meter { -2.0f };
    std::atomic<float> inputPowerRatio { -1.0f };
};
