#pragma once

#include "Source/MeterFeed.h"
#include "Language.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_dsp/juce_dsp.h>

class ParallaxProcessor;

class ParallaxMeters final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit ParallaxMeters(ParallaxProcessor&);
    ~ParallaxMeters() override;
    void paint(juce::Graphics&) override;
    void refresh();
    void setLanguage(parallax::ui::Strings);
    int peakBin() const noexcept;

private:
    static constexpr int order = 11, n = 1 << order;
    void analyse();
    void describe();
    parallax::ui::Strings tr;
    ParallaxProcessor& plugin;
    juce::dsp::FFT fft { order };
    std::array<parallax::MeterFeed::Sample, n> samples {};
    std::array<float, n> window {};
    std::array<float, n * 2> work {};
    std::array<float, n / 2> db {};
    int cursor = 0, idle = 0;
    float shrink = 0, limiting = 0, sampleRate = 48000, scopeScale = 1;
    parallax::CorrelationReading correlation;
};
