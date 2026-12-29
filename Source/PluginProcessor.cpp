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
    activated.store(true);
    applyOpeningProgram();
    smoothing.prepare(sampleRate);
    stereo.prepare(sampleRate);
    feed->sampleRate.store(float(sampleRate), std::memory_order_release);
    meter.store(-2.0f, std::memory_order_relaxed);
    inputPowerRatio.store(-1.0f, std::memory_order_relaxed);
}

void ParallaxProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    render(buffer, false);
}

void ParallaxProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    render(buffer, true);
}

void ParallaxProcessor::render(juce::AudioBuffer<float>& buffer, bool bypassed)
{
    juce::ScopedNoDenormals noDenormals;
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

    feed->beginBlock();
    for (int i = 0; i < frames; ++i)
    {
        const auto controls = smoothing.next();
        const auto output = stereo.process({ left[i], right[i] }, controls, bypassed);
        feed->push(stereo.stereoScene(), output, stereo.sideFactor(), stereo.limiterGain());
        left[i] = output.left;
        right[i] = output.right;
    }
    feed->publish();
    inputPowerRatio.store(stereo.referenceRatio(), std::memory_order_relaxed);
    const auto reading = stereo.correlation();
    meter.store(reading.valid ? reading.value : -2.0f, std::memory_order_relaxed);
}

int ParallaxProcessor::getCurrentProgram()
{
    const int pending = openingProgram.load();
    return pending >= 0 ? pending : std::max(0, bank.current());
}

void ParallaxProcessor::setCurrentProgram(int index)
{
    if (! juce::isPositiveAndBelow(index, getNumPrograms()))
        return;
    // Ardour può inviare il programma di fabbrica prima dello stato della
    // sessione. Notificarne subito i valori accoderebbe modifiche obsolete
    // nell'host, che le riapplicherebbe al primo blocco dopo il ripristino.
    if (wrapperType == wrapperType_VST3 && ! activated.load())
    {
        openingProgram.store(index);
        if (! activated.load()) return;
        applyOpeningProgram();
        return;
    }
    bank.apply(bank.factory(index), false);
}

void ParallaxProcessor::applyOpeningProgram()
{
    if (const int pending = openingProgram.exchange(-1); pending >= 0)
        bank.apply(bank.factory(pending), false);
}

void ParallaxProcessor::getStateInformation(juce::MemoryBlock& data)
{
    applyOpeningProgram();
    parallax::saveState(parameters, data);
}

void ParallaxProcessor::setStateInformation(const void* data, int bytes)
{
    if (parallax::restoreState(parameters, data, bytes))
        openingProgram.store(-1);
}

juce::AudioProcessorEditor* ParallaxProcessor::createEditor()
{
    activated.store(true);
    applyOpeningProgram();
    return new ParallaxEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ParallaxProcessor();
}
