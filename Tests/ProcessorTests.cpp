#include "Source/PluginProcessor.h"
#include <iostream>
#include <memory>
#include <stdexcept>

namespace
{
    void check(bool passed, const char* message)
    {
        if (! passed)
            throw std::runtime_error(message);
    }

    void checkAudio(ParallaxProcessor& processor, int inputs)
    {
        auto layout = processor.getBusesLayout();
        layout.inputBuses.set(0, juce::AudioChannelSet::canonicalChannelSet(inputs));
        check(processor.setBusesLayout(layout), "Layout rifiutato");
        check(processor.getTotalNumInputChannels() == inputs, "Numero ingressi errato");
        check(processor.getTotalNumOutputChannels() == 2, "Numero uscite errato");

        for (double rate : { 44100.0, 48000.0, 96000.0 })
        {
            processor.setRateAndBufferSizeDetails(rate, 1024);
            processor.prepareToPlay(rate, 1024);
            check(processor.getLatencySamples() == 0, "Latenza dichiarata diversa da zero");
            juce::MidiBuffer midi;
            for (int size : { 0, 1, 32, 127, 512, 1024, 64 })
            {
                juce::AudioBuffer<float> buffer(2, size);
                for (int pattern = 0; pattern < 4; ++pattern)
                {
                    for (int i = 0; i < size; ++i)
                    {
                        const float values[] = { 0.0f, i == 0 ? 1.0f : 0.0f,
                                                 i % 2 == 0 ? -1.0f : 1.0f, 0.25f };
                        buffer.setSample(0, i, values[pattern]);
                        buffer.setSample(1, i, inputs == 1 ? 0.75f : -0.5f * values[pattern]);
                    }
                    const auto original = buffer;
                    processor.processBlock(buffer, midi);
                    for (int i = 0; i < size; ++i)
                    {
                        const auto left = buffer.getSample(0, i);
                        const auto right = buffer.getSample(1, i);
                        check(left == original.getSample(0, i), "Canale L alterato");
                        check(right == original.getSample(inputs - 1, i), "Canale R errato");
                        if (inputs == 1)
                            check((left + right) * 0.5f == original.getSample(0, i), "Somma mono errata");
                    }
                }
            }
            processor.releaseResources();
        }
    }
}

int main()
{
    try
    {
        juce::ScopedJuceInitialiser_GUI gui;
        ParallaxProcessor processor;
        // Il controllo di trasparenza misura il percorso dry anche con il DSP attivo.
        processor.parameters.getParameter("mix")->setValueNotifyingHost(0.0f);
        check(! processor.acceptsMidi() && ! processor.producesMidi(), "MIDI inatteso");
        auto invalid = processor.getBusesLayout();
        invalid.outputBuses.set(0, juce::AudioChannelSet::mono());
        check(! processor.checkBusesLayoutSupported(invalid), "Uscita mono accettata");
        invalid = processor.getBusesLayout();
        invalid.inputBuses.set(0, juce::AudioChannelSet::create5point1());
        check(! processor.checkBusesLayoutSupported(invalid), "Ingresso surround accettato");

        checkAudio(processor, 2);
        {
            std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
            check(editor && editor->getWidth() > 0 && editor->getHeight() > 0, "Editor assente");
        }
        checkAudio(processor, 1);
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
