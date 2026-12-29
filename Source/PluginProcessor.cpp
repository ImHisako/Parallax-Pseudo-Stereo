#include "PluginProcessor.h"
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
    applyOpeningProgram();
    smoothing.prepare(sampleRate);
    stereo.prepare(sampleRate);
    feed->sampleRate.store(float(sampleRate), std::memory_order_release);
    meter.store(-2.0f, std::memory_order_relaxed);
    inputPowerRatio.store(-1.0f, std::memory_order_relaxed);
}

void ParallaxProcessor::reset()
{
    stereo.reset();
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
    if (frames == 0 || buffer.getNumChannels() < 2)
        return;

    // Durante il primo giro del message loop si può ricevere un programma
    // senza stato. Usarne subito la copia immutabile senza notifiche in audio.
    started.store(true, std::memory_order_relaxed);
    const int pending = openingProgram.load(std::memory_order_acquire);
    smoothing.setInitialPatch(pending >= 0 ? &bank.factory(pending) : nullptr);
    double bpm = 0;
    if (smoothing.needsTempo())
        if (auto* playHead = getPlayHead())
            if (const auto position = playHead->getPosition())
                bpm = position->getBpm().orFallback(0.0);
    smoothing.updateTargets(bpm);

    auto* left = buffer.getWritePointer(0);
    auto* right = buffer.getWritePointer(1);
    const auto* inputRight = getTotalNumInputChannels() == 1 ? left : right;
    const bool collect = feed->beginBlock();
    const bool moving = smoothing.isMoving();
    const auto fixed = moving ? parallax::Controls {} : smoothing.next();
    // Il percorso comune con editor chiuso e valori fissi non attraversa
    // gli aggiornamenti di tutte le rampe e dei meter ad ogni campione.
    const auto processSample = [&](int i, const parallax::Controls& c)
    {
        const auto output = stereo.process({ left[i], inputRight[i] }, c, bypassed);
        left[i] = output.left;
        right[i] = output.right;
        return output;
    };
    if (! moving && ! collect)
    {
        for (int i = 0; i < frames; ++i)
            processSample(i, fixed);
    }
    else
    {
        for (int i = 0; i < frames; ++i)
        {
            const auto output = moving ? processSample(i, smoothing.next()) : processSample(i, fixed);
            if (collect) feed->push(stereo.stereoScene(), output, stereo.sideFactor(), stereo.limiterGain());
        }
    }
    if (collect) feed->publish();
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
    if (wrapperType == wrapperType_VST3 && ! started.load())
    {
        openingProgram.store(index);
        // Anche setActive può precedere setState nella stessa chiamata
        // di caricamento. Attendere il ritorno al loop del controller.
        triggerAsyncUpdate();
        return;
    }
    openingProgram.store(-1);
    bank.apply(bank.factory(index), false);
}

void ParallaxProcessor::applyOpeningProgram()
{
    if (int pending = openingProgram.load(); pending >= 0)
    {
        bank.apply(bank.factory(pending), false);
        openingProgram.compare_exchange_strong(pending, -1);
    }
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
    started.store(true);
    applyOpeningProgram();
    return new ParallaxEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ParallaxProcessor();
}
