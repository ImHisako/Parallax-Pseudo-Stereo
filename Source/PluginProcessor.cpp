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
    return (source && (output == juce::AudioChannelSet::stereo() || output.getAmbisonicOrder() == 1
                      || output == juce::AudioChannelSet::create5point1()
                      || output == juce::AudioChannelSet::create7point1point2()))
        || (input.getAmbisonicOrder() == 1 && output == juce::AudioChannelSet::stereo());
}

void ParallaxProcessor::prepareToPlay(double sampleRate, int)
{
    // setActive può arrivare fra programma e stato. Inizializza il DSP
    // senza inviare all'host i valori provvisori del preset di fabbrica.
    const int pending = openingProgram.load();
    smoothing.prepare(sampleRate, pending >= 0 ? &bank.factory(pending) : nullptr);
    stereo.prepare(sampleRate);
    calibration.prepare(sampleRate);
    encoder.prepare(sampleRate);
    bandRatio.store(0, std::memory_order_relaxed);
    if (getTotalNumOutputChannels() >= 6)
    {
        using Set = juce::AudioChannelSet;
        const auto layout = getChannelLayoutOfBus(false, 0);
        const bool elevated = layout.size() == 10;
        bed.prepare(sampleRate, elevated);
        const Set::ChannelType channels[] {
            Set::left, Set::right, Set::centre, Set::LFE,
            elevated ? Set::leftSurroundSide : Set::leftSurround,
            elevated ? Set::rightSurroundSide : Set::rightSurround,
            Set::leftSurroundRear, Set::rightSurroundRear, Set::topSideLeft, Set::topSideRight
        };
        for (int i = 0; i < layout.size(); ++i)
            channelMap[size_t(i)] = layout.getChannelIndexForType(channels[i]);
    }
    feed->sampleRate.store(float(sampleRate), std::memory_order_release);
    meter.store(-2.0f, std::memory_order_relaxed);
    inputPowerRatio.store(-1.0f, std::memory_order_relaxed);
}

void ParallaxProcessor::reset()
{
    stereo.reset();
    calibration.cancel();
    encoder.reset();
    bed.reset();
    bandRatio.store(0, std::memory_order_relaxed);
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
    if (outputs == 2 && inputs <= 2)
        calibration.process(left, inputRight, frames);
    const bool collect = feed->beginBlock();
    const bool moving = smoothing.isMoving();
    const auto fixed = moving ? parallax::Controls {} : smoothing.next();
    if (outputs == 6 || outputs == 10)
    {
        auto* const* channels = buffer.getArrayOfWritePointers();
        for (int i = 0; i < frames; ++i)
        {
            const auto out = bed.process(left[i], inputRight[i], moving ? smoothing.next() : fixed, bypassed);
            for (int j = 0; j < outputs; ++j)
                channels[channelMap[size_t(j)]][i] = out[size_t(j)];
            if (collect) feed->push({out[0], out[1]}, {out[0], out[1]}, 1, 1);
        }
        if (collect)
        {
            feed->orbitTurns.store(bed.turns(), std::memory_order_relaxed);
            feed->publish();
        }
        return;
    }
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
    if (! moving && ! collect && inputs != 4)
        stereo.processBlock(left, right, inputRight, frames, fixed, bypassed);
    else if (! moving && ! collect)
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
        for (size_t i = 0; i < feed->sceneDistance.size(); ++i)
        {
            const auto& d = stereo.sceneDirection(i);
            feed->sceneDistance[i].store(stereo.sceneDistance(i), std::memory_order_relaxed);
            feed->scenePosition[3 * i].store(d.x, std::memory_order_relaxed);
            feed->scenePosition[3 * i + 1].store(d.y, std::memory_order_relaxed);
            feed->scenePosition[3 * i + 2].store(d.z, std::memory_order_relaxed);
        }
        feed->publish();
    }
    const auto& lo = stereo.getAnalysis().band(0);
    const auto& hi = stereo.getAnalysis().band(1);
    // Rapporto fra le ampiezze stereo relative sopra e sotto 1,8 kHz.
    const bool enough = std::min(lo.midPower, hi.midPower) > 1.e-7f
                     && std::min(lo.sidePower, hi.sidePower) > 1.e-10f;
    bandRatio.store(enough ? (hi.sidePower / hi.midPower) / (lo.sidePower / lo.midPower) : 0,
                    std::memory_order_relaxed);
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
        // Il message loop può girare anche durante il caricamento. Pubblica
        // il solo programma senza stato dopo l'avvio effettivo dell'audio.
        startTimer(20);
        return;
    }
    openingProgram.store(-1);
    bank.apply(bank.factory(index), false);
}

void ParallaxProcessor::applyOpeningProgram()
{
    stopTimer();
    if (int pending = openingProgram.load(); pending >= 0)
    {
        bank.apply(bank.factory(pending), false);
        openingProgram.compare_exchange_strong(pending, -1);
    }
}

void ParallaxProcessor::getStateInformation(juce::MemoryBlock& data)
{
    const int pending = openingProgram.load();
    if (pending >= 0 && ! started.load())
    {
        parallax::saveState(parameters, data, &bank.factory(pending));
        return;
    }
    applyOpeningProgram();
    parallax::saveState(parameters, data);
}

void ParallaxProcessor::setStateInformation(const void* data, int bytes)
{
    stopTimer();
    if (parallax::restoreState(parameters, data, bytes))
        openingProgram.store(-1);
    else if (openingProgram.load() >= 0)
        startTimer(20);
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
