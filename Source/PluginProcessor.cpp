#include "PluginProcessor.h"
#include "DSP/DryPath.h"
#include "GUI/PluginEditor.h"

ParallaxProcessor::ParallaxProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

bool ParallaxProcessor::isBusesLayoutSupported(const BusesLayout& layout) const
{
    const auto& input = layout.getMainInputChannelSet();
    return (input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo())
        && layout.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ParallaxProcessor::prepareToPlay(double sampleRate, int)
{
    smoothing.prepare(sampleRate);
}

void ParallaxProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const int frames = buffer.getNumSamples();
    if (frames == 0)
        return;

    double bpm = 0;
    if (smoothing.needsTempo())
        if (auto* playHead = getPlayHead())
            if (const auto position = playHead->getPosition())
                bpm = position->getBpm().orFallback(0.0);
    smoothing.updateTargets(bpm);

    auto* left = buffer.getWritePointer(0);
    auto* right = buffer.getWritePointer(1);
    if (getTotalNumInputChannels() == 1)
        parallax::duplicateMono(left, right, frames);

    for (int i = 0; i < frames; ++i)
    {
        const auto controls = smoothing.next();
        // Il ramo wet arriva nella fase 5. Il guadagno agisce anche con Mix a zero.
        left[i] *= controls.gain;
        right[i] *= controls.gain;
    }
}

void ParallaxProcessor::getStateInformation(juce::MemoryBlock& data)
{
    parallax::saveState(parameters, data);
}

void ParallaxProcessor::setStateInformation(const void* data, int bytes)
{
    parallax::restoreState(parameters, data, bytes);
}

juce::AudioProcessorEditor* ParallaxProcessor::createEditor()
{
    return new ParallaxEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ParallaxProcessor();
}
