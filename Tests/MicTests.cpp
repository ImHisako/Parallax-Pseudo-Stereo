#include "Source/MicStream.h"
#include "Driver/StereoPipe.h"
#include <iostream>
#include <stdexcept>

namespace
{
    namespace p = parallax;
    using Pipe = parallax_mic::StereoPipe;

    void require(bool ok, const char* message)
    {
        if (! ok) throw std::runtime_error(message);
    }

    void routing()
    {
        using Mic = p::MicStream;
        require(Mic::destination({ "Headphones", "Speakers" }).isEmpty(), "Uscita fisica selezionata");
        require(Mic::destination({ "Parallax Send", "Speakers (Parallax Stereo Mic)" }).isEmpty(),
                "Uscita ambigua");
        require(Mic::destination({ "Headphones", "Altoparlanti (Parallax Stereo Mic)" })
                == "Altoparlanti (Parallax Stereo Mic)", "Destinazione Windows localizzata");
        require(Mic::isParallax("Microfono (Parallax Stereo Mic)"), "Rischio di feedback");
        Mic mic;
        require(! mic.active() && mic.prepare(127), "Inizializzazione microfono");
        require(mic.processor.getLatencySamples() == 0, "Ritardo del processore");
        const auto patch = mic.processor.bank.capture();
        require(patch[p::fullAutoPan] == 1 && patch[p::panDepth] == 100
                && patch[p::mix] == 100 && patch[p::outputGain] < -6, "Impostazioni voce");
        std::array<float, 480> x, left, right;
        float* output[] = { left.data(), right.data() };
        x.fill(0.75f);
        left.fill(1);
        right.fill(1);
        mic.audioDeviceIOCallbackWithContext(nullptr, 0, output, 2, 480, {});
        require(left == std::array<float, 480> {} && right == left, "Invio senza sorgente");

        Pipe pipe {};
        pipe.running(false, true);
        pipe.running(true, true);
        const float gain = juce::Decibels::decibelsToGain(patch[p::outputGain]);
        for (int k = 0; k <= 400; ++k)
        {
            mic.render(x.data(), output, 480);
            std::array<short, 960> pcm, captured;
            for (int i = 0; i < 480; ++i)
            {
                const float l = left[i], r = right[i];
                require(std::abs(0.5f * (l + r) - x[i] * gain) < 1.e-6f, "Somma mono errata");
                pcm[2 * i] = short(l * 32767);
                pcm[2 * i + 1] = short(r * 32767);
            }
            pipe.send(reinterpret_cast<const unsigned char*>(pcm.data()), sizeof(pcm));
            pipe.receive(reinterpret_cast<unsigned char*>(captured.data()), sizeof(captured));
            require(captured == pcm, "Perdita o scambio dei canali PCM");
            if (k == 0 || k == 400) require(captured[0] == 0 && captured[1] > 23000, "Destra");
            if (k == 200) require(captured[1] == 0 && captured[0] > 23000, "Sinistra");
            if (k == 100 || k == 300) require(std::abs(captured[0] - captured[1]) <= 1, "Centro");
        }
    }

    void transport()
    {
        Pipe pipe {};
        using Data = std::array<unsigned char, 4 * Pipe::prime>;
        Data src, dst;
        src.fill(39);
        auto silent = [&]
        {
            dst.fill(255);
            pipe.receive(dst.data(), unsigned(dst.size()));
            require(dst == Data {}, "Campioni inattesi sul microfono");
        };
        auto send = [&] { pipe.send(src.data(), unsigned(src.size())); };
        send();
        silent();
        pipe.running(true, true);
        pipe.running(false, true);
        pipe.send(src.data(), 4);
        silent();
        pipe.send(src.data() + 4, unsigned(src.size()) - 4);
        pipe.receive(dst.data(), unsigned(dst.size()));
        require(src == dst, "Accumulo iniziale");
        silent();
        for (bool input : { true, false })
        {
            send();
            pipe.running(input, false);
            pipe.running(input, true);
            silent();
        }
        send();
        pipe.discontinuity();
        silent();
        send();
        pipe.protect(true);
        silent();
        send();
        pipe.protect(false);
        silent();
        for (unsigned i = 0; i <= Pipe::capacity / Pipe::prime; ++i) send();
        silent();
        send();
        pipe.receive(dst.data(), unsigned(dst.size()));
        require(src == dst, "Ripresa dopo overflow");
    }

    void automation()
    {
        ParallaxProcessor instance;
        auto patch = instance.bank.capture();
        patch[p::width] = 0;
        patch[p::rate] = 0.01f;
        instance.bank.apply(patch, false);
        instance.prepareToPlay(48000, 127);
        juce::AudioBuffer<float> block(2, 127);
        juce::MidiBuffer midi;
        float last = 0.125f;
        auto transition = [&](float expected, bool bypass = false)
        {
            instance.bank.apply(patch, false);
            for (int j = 0; j < 10; ++j)
            {
                for (int ch = 0; ch < 2; ++ch)
                    std::fill_n(block.getWritePointer(ch), 127, 0.125f);
                if (bypass) instance.processBlockBypassed(block, midi);
                else instance.processBlock(block, midi);
                for (int i = 0; i < 127; ++i)
                {
                    const auto l = block.getSample(0, i), r = block.getSample(1, i);
                    require(std::abs(l - last) < 0.001f, "Salto durante il cambio del pan");
                    require(std::abs(l + r - 0.25f) < 1.e-6f, "Variazione del Mid");
                    last = l;
                }
            }
            require(std::abs(last - expected) < 1.e-6f, "Livello a fine transizione");
        };
        patch[p::fullAutoPan] = 1;
        transition(0);
        patch[p::panReverse] = 1;
        transition(0.25f);
        patch[p::mix] = 50;
        transition(0.1875f);
        patch[p::monoCheck] = 1;
        transition(0.125f);
        patch[p::monoCheck] = 0;
        transition(0.1875f);
        transition(0.125f, true);
        transition(0.1875f);
        patch[p::mix] = 0;
        transition(0.125f);
        patch[p::mix] = 100;
        transition(0.25f);
        patch[p::fullAutoPan] = 0;
        transition(0.125f);
    }

    void movement(int rate, int channels, bool reverse)
    {
        ParallaxProcessor processor;
        auto layout = processor.getBusesLayout();
        layout.inputBuses.set(0, juce::AudioChannelSet::canonicalChannelSet(channels));
        require(processor.setBusesLayout(layout), "Layout canali");
        auto patch = processor.bank.capture();
        patch[p::fullAutoPan] = 1;
        patch[p::panReverse] = reverse ? 1 : 0;
        patch[p::rate] = 1;
        processor.bank.apply(patch, false);
        processor.setRateAndBufferSizeDetails(rate, 127);
        processor.prepareToPlay(rate, 127);
        juce::MidiBuffer midi;
        for (int t = 0; t <= rate;)
        {
            const int size = (t % 2 == 0 ? 127 : 256);
            juce::AudioBuffer<float> block(2, size);
            for (int i = 0; i < size; ++i)
            {
                block.setSample(0, i, 0.125f);
                block.setSample(1, i, channels == 1 ? -1.0f : 0.125f);
            }
            processor.processBlock(block, midi);
            for (int i = 0; i < size; ++i, ++t)
            {
                const auto l = block.getSample(reverse ? 1 : 0, i), r = block.getSample(reverse ? 0 : 1, i);
                require(std::abs(l + r - 0.25f) < 1.e-6f, "Livello mono");
                if (t == 0 || t == rate) require(l == 0 && r == 0.25f, "Inizio o fine ciclo");
                if (t == rate / 2) require(r == 0 && l == 0.25f, "Meta ciclo");
            }
        }
        patch[p::panDepth] = 0;
        processor.bank.apply(patch, false);
        juce::AudioBuffer<float> buf(2, rate / 20);
        for (int i = 0; i < buf.getNumSamples(); ++i)
            for (int ch = 0; ch < 2; ++ch) buf.setSample(ch, i, 0.125f);
        processor.processBlock(buf, midi);
        for (int ch = 0; ch < 2; ++ch)
            require(buf.getSample(ch, buf.getNumSamples() - 1) == 0.125f, "Pan Depth zero");
    }
}

int main()
{
    try
    {
        juce::ScopedJuceInitialiser_GUI gui;
        transport();
        routing();
        automation();
        for (int rate : { 44100, 48000, 96000 })
            for (int channels : { 1, 2 })
                for (bool reverse : { true, false }) movement(rate, channels, reverse);
        std::cout << "MIC_OK full_pan=ok pcm16_stereo=ok stops=ok overflow=ok\n";
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
