#pragma once

#include "Source/Parameters.h"

class ParallaxProcessor;

class ParallaxEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ParallaxEditor(ParallaxProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    using State = parallax::State;
    std::array<std::unique_ptr<juce::Slider>, parallax::count> sliders;
    juce::ComboBox character, sync;
    juce::ToggleButton safe { "Mono Safe" };
    std::array<std::unique_ptr<State::SliderAttachment>, parallax::count> bindings;
    std::unique_ptr<State::ComboBoxAttachment> characterBinding, syncBinding;
    std::unique_ptr<State::ButtonAttachment> safeBinding;
};
