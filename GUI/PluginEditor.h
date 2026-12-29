#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

class ParallaxEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ParallaxEditor(juce::AudioProcessor&);
    void paint(juce::Graphics&) override;
};
