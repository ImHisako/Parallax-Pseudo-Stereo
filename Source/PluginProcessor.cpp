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
    const auto& output = layout.getMainOutputChannelSet();
    const bool source = input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo();
    return (source && (output == juce::AudioChannelSet::stereo() || output.getAmbisonicOrder() == 1))
        || (input.getAmbisonicOrder() == 1 && output == juce::AudioChannelSet::stereo());
}

void ParallaxProcessor::prepareToPlay(double sampleRate, int)
{
    applyOpeningProgram();
    smoothing.prepare(sampleRate);
    stereo.prepare(sampleRate);
    encoder.prepare(sampleRate);
    feed->sampleRate.store(float(sampleRate), std::memory_order_release);
    meter.store(-2.0f, std::memory_order_relaxed);
    inputPowerRatio.store(-1.0f, std::memory_order_relaxed);
}

void ParallaxProcessor::reset()
{
    stereo.reset();
    encoder.reset();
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
    const int inputs = getTotalNumInputChannels(), outputs = getTotalNumOutputChannels();
    if (frames == 0 || buffer.getNumChannels() < std::max(inputs, outputs))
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
    const auto* inputRight = inputs == 1 ? left : right;
    const bool collect = feed->beginBlock();
    const bool moving = smoothing.isMoving();
    const auto fixed = moving ? parallax::Controls {} : smoothing.next();
    if (outputs == 4)
    {
        auto* z = buffer.getWritePointer(2);
        auto* x = buffer.getWritePointer(3);
        for (int i = 0; i < frames; ++i)
        {
            const auto mid = 0.5f * (parallax::spatialInput(left[i]) + parallax::spatialInput(inputRight[i]));
            const auto field = encoder.process(mid, moving ? smoothing.next() : fixed, bypassed);
            left[i] = field.w;
            right[i] = field.y;
            z[i] = field.z;
            x[i] = field.x;
            if (collect)
            {
                // Anteprima stereo dei meter, mai inviata al bus AmbiX.
                const parallax::Stereo preview { field.w + field.y * 0.5f, field.w - field.y * 0.5f };
                feed->push(preview, preview, 1, 1);
            }
        }
        if (collect)
        {
            feed->orbitTurns.store(encoder.turns(), std::memory_order_relaxed);
            feed->publish();
        }
        return;
    }
    const auto* z = inputs == 4 ? buffer.getReadPointer(2) : nullptr;
    const auto* x = inputs == 4 ? buffer.getReadPointer(3) : nullptr;
    // Il percorso comune con editor chiuso e valori fissi non attraversa
    // gli aggiornamenti di tutte le rampe e dei meter ad ogni campione.
    const auto processSample = [&](int i, const parallax::Controls& c)
    {
        // Leggere tutti i canali ACN prima di sovrascrivere W e Y in-place.
        const auto output = [&]
        {
            if (inputs != 4) return stereo.process({ left[i], inputRight[i] }, c, bypassed);
            const parallax::Ambisonic field { left[i], right[i], z[i], x[i] };
            const float w = parallax::spatialInput(field.w);
            return stereo.process({ w, w }, c, bypassed, &field);
        }();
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
    if (collect)
    {
        feed->orbitTurns.store(stereo.spatialTurns(), std::memory_order_relaxed);
        feed->publish();
    }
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
