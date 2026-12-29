#pragma once

#include "Source/Parameters.h"

class ParallaxProcessor;

class ParallaxEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ParallaxEditor(ParallaxProcessor&);
    ~ParallaxEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void finishDrawing();
    using State = parallax::State;
    ParallaxProcessor& plugin;
    std::array<std::unique_ptr<juce::Component>, parallax::curve0> controls;
    std::array<std::unique_ptr<State::SliderAttachment>, parallax::curve0> sliders;
    std::array<std::unique_ptr<State::ComboBoxAttachment>, parallax::curve0> choices;
    std::array<std::unique_ptr<State::ButtonAttachment>, parallax::curve0> buttons;
    std::array<juce::RangedAudioParameter*, 8> points {};
    int previous = -1;
    float previousValue = 0;
    bool drawing = false;
};
