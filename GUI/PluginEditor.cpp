#include "PluginEditor.h"

ParallaxEditor::ParallaxEditor(juce::AudioProcessor& processor)
    : AudioProcessorEditor(processor)
{
    setSize(360, 140);
}

void ParallaxEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff161922));
    g.setColour(juce::Colour(0xff7ee8cf));
    g.setFont(28.0f);
    g.drawText("Parallax", 24, 20, getWidth() - 48, 42, juce::Justification::centredLeft);
    g.setColour(juce::Colours::white);
    g.setFont(16.0f);
    g.drawText("Segnale diretto  /  0 campioni di latenza", 24, 75, getWidth() - 48, 24,
               juce::Justification::centredLeft);
}
