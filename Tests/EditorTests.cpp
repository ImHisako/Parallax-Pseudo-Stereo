#include "GUI/PluginEditor.h"
#include "Source/PluginProcessor.h"
#include <iostream>
#include <stdexcept>

namespace
{
    namespace p = parallax;
    namespace u = parallax::ui;

    void require(bool ok, const char* message)
    {
        if (! ok) throw std::runtime_error(message);
    }

    bool close(float a, float b) { return std::abs(a - b) < 0.001f; }

    float luminance(juce::Colour c)
    {
        const auto channel = [](float x)
        {
            return x <= 0.04045f ? x / 12.92f : std::pow((x + 0.055f) / 1.055f, 2.4f);
        };
        return 0.2126f * channel(c.getFloatRed()) + 0.7152f * channel(c.getFloatGreen())
               + 0.0722f * channel(c.getFloatBlue());
    }

    void contrast()
    {
        for (auto fg : { u::soft, u::text, u::mint, u::copper, u::lilac })
            for (auto bg : { u::ink, u::card, u::field })
                require((luminance(fg) + 0.05f) / (luminance(bg) + 0.05f) >= 4.5f,
                        "Contrasto del testo sotto 4,5:1");
        require((luminance(u::text) + 0.05f) / (luminance(u::line) + 0.05f) >= 4.5f,
                "Contrasto insufficiente sui pulsanti");
    }

    void bankAndAudio()
    {
        ParallaxProcessor instance;
        const char* names[] = { "Init", "Vocal Close", "Vocal Wide", "Acoustic Guitar", "Synth Pad",
                                "Drum Room", "Broadcast Safe", "Extreme FX" };
        require(instance.getNumPrograms() == int(std::size(names)), "Banca incompleta");
        const auto defaults = instance.bank.capture();
        for (int i = 0; i < instance.getNumPrograms(); ++i)
        {
            instance.setCurrentProgram(i);
            require(instance.getProgramName(i) == names[i] && instance.getCurrentProgram() == i,
                    "Richiamo preset incoerente");
            const auto snapshot = instance.bank.capture();
            const auto xml = p::Bank::encode(snapshot);
            p::Patch saved {};
            require(p::Bank::decode(xml, saved), "Preset XML non leggibile");
            for (int k = 0; k < p::count; ++k)
                require(close(saved[k], snapshot[k]), p::definitions[k].id);
            const auto copy = saved;
            auto v1 = juce::parseXML(xml);
            v1->setAttribute("version", 1);
            for (auto k : { p::fullAutoPan, p::panDepth, p::panReverse })
                v1->removeAttribute(p::definitions[k].id);
            saved[p::fullAutoPan] = 1;
            require(p::Bank::decode(v1->toString(), saved) && saved == copy, "Preset v1 non migrato");
            for (auto invalid : { xml.replace("width=", "missing="), xml.replace("version=\"2\"", "version=\"9\""),
                                  xml.replace("width=\"", "width=\"nan"), xml.replace("width=\"", "width=\"999") })
                require(! p::Bank::decode(invalid, saved) && saved == copy, "Preset non valido accettato");
        }
        instance.setCurrentProgram(0);
        require(instance.bank.capture() == defaults, "Init non ripristina i valori originali");

        juce::MidiBuffer midi;
        for (int rate : { 44100, 48000, 96000 })
        {
            instance.setRateAndBufferSizeDetails(rate, 257);
            instance.prepareToPlay(rate, 257);
            require(instance.getLatencySamples() == 0, "Ritardo introdotto dai preset");
            for (int program = 0; program < instance.getNumPrograms(); ++program)
            {
                instance.setCurrentProgram(program);
                const float gain = juce::Decibels::decibelsToGain(instance.bank.capture()[p::outputGain]);
                double sidePower = 0;
                for (int block = 0; block < 40; ++block)
                {
                    juce::AudioBuffer<float> buffer(2, 257);
                    for (int i = 0; i < 257; ++i)
                    {
                        const int pos = 257 * block + i;
                        const float x = 0.1f * std::sin(6.2831853f * 1240 * pos / rate);
                        buffer.setSample(0, i, x);
                        buffer.setSample(1, i, x);
                    }
                    const auto dry = buffer;
                    instance.processBlock(buffer, midi);
                    for (int i = 0; i < 257; ++i)
                    {
                        const float l = buffer.getSample(0, i), r = buffer.getSample(1, i);
                        require(std::isfinite(l) && std::isfinite(r) && std::max(std::abs(l), std::abs(r)) <= 1,
                                "Instabilita' al cambio di preset");
                        if (block >= 10)
                        {
                            require(std::abs((l + r) / 2 - dry.getSample(0, i) * gain) < 1.e-6f,
                                    "Somma mono errata con preset");
                            sidePower += (l - r) * (l - r);
                        }
                    }
                }
                require(sidePower > 1.e-6, "Preset senza apertura");
            }
        }
        require(! std::isfinite(instance.inputRatio()), "Riferimento accettato su doppio mono");
    }

    void hostRestoreOrder()
    {
        ParallaxProcessor original;
        original.setCurrentProgram(4);
        auto modified = original.bank.capture();
        modified[p::width] = 150;
        modified[p::curve0] = -50;
        original.bank.apply(modified, false);
        juce::MemoryBlock state;
        original.getStateInformation(state);

        using Processor = juce::AudioProcessor;
        for (const bool alreadyActive : { false, true })
        for (const bool session : { false, true })
        {
            Processor::setTypeOfNextNewPlugin(Processor::wrapperType_VST3);
            ParallaxProcessor reopened;
            Processor::setTypeOfNextNewPlugin(Processor::wrapperType_Undefined);
            if (alreadyActive) reopened.prepareToPlay(48000, 128);
            reopened.setCurrentProgram(4);
            require(reopened.getCurrentProgram() == 4 && close(reopened.bank.capture()[p::width], 100),
                    "Valori di fabbrica inviati prima dello stato VST3");
            if (session)
                reopened.setStateInformation(state.getData(), int(state.getSize()));
            if (! alreadyActive) reopened.prepareToPlay(48000, 128);
            juce::MidiBuffer midi;
            juce::AudioBuffer<float> block(2, 128);
            block.clear();
            reopened.processBlock(block, midi);
            juce::MemoryBlock saved;
            reopened.getStateInformation(saved);
            auto result = reopened.bank.capture();
            require(close(result[p::width], session ? 150.0f : 145.0f)
                    && close(result[p::motion], 48) && close(result[p::curve0], session ? -50.0f : 0.0f),
                    "Conflitto fra programma e stato della sessione");
            reopened.setCurrentProgram(2);
            require(close(reopened.bank.capture()[p::width], 134), "Cambio programma VST3 in uso");
        }
    }

    void assist()
    {
        p::WidthAssistant assistant;
        assistant.prepare(48000);
        p::Controls c;
        c.autoMode = 1;
        float value = 0;
        for (int i = 0; i < 48000; ++i)
            value = assistant.process(0.1f, 0.05f, 0.05f, c, p::SourceKind::attack);
        require(value < 0.6f && close(assistant.referenceRatio(), 0.25f), "Auto o lettura Side/Mid errata");
        c.autoMode = 0;
        c.referenceMatch = 1;
        c.referencePower = 0.04f;
        for (int i = 0; i < 144000; ++i)
            value = assistant.process(0.1f, 0, 0.05f, c, p::SourceKind::tonal);
        require(std::abs(value - 0.4f) < 0.01f, "Match non converge sul riferimento");
        c.width = 0;
        require(assistant.process(1, 0, 0, c, p::SourceKind::tonal) == 0, "Match riapre Width a zero");
    }

    void fifo()
    {
        auto feed = std::make_unique<p::MeterFeed>();
        feed->start();
        for (int pass = 0; pass < 3; ++pass)
        {
            feed->beginBlock();
            for (unsigned i = 0; i < p::MeterFeed::capacity + 5; ++i)
                feed->push({ float(i), 0 }, {}, 0.8f, 0.75f);
            feed->publish();
            unsigned j = 0;
            const auto count = feed->drain([&](auto v) { require(v.scene.left == float(j++), "Ordine FIFO"); });
            require(count == p::MeterFeed::capacity && close(feed->widthFloor.load(), 0.8f)
                    && close(feed->gainFloor.load(), 0.75f), "Saturazione dei meter");
        }
        feed->stop();
        feed->beginBlock();
        feed->push({}, {}, 1, 1);
        feed->publish();
        require(feed->drain([](auto) {}) == 0, "Acquisizione grafica a editor chiuso");
    }

    void userInterface(const juce::File& destination)
    {
        ParallaxProcessor instance;
        instance.setRateAndBufferSizeDetails(48000, 512);
        instance.prepareToPlay(48000, 512);
        ParallaxEditor editor(instance);
        require(editor.isResizable(), "Editor fisso");
        require(! editor.findChildWithID("voicemeeter"), "Menu VST2 negli altri formati");
        editor.enableVoicemeeter();
        auto get = [&](const char* id)
        {
            auto* control = editor.findChildWithID(id);
            require(control && control->getTitle().isNotEmpty(), id);
            return control;
        };
        require(get("voicemeeter")->isVisible(), "Menu Voicemeeter assente");
        auto click = [&](const char* id)
        {
            auto* button = dynamic_cast<juce::TextButton*>(get(id));
            require(button != nullptr, id);
            button->onClick();
        };
        auto* browser = dynamic_cast<juce::ComboBox*>(get("presets"));
        require(browser && browser->getNumItems() == 8, "Preset browser incompleto");
        browser->setSelectedId(5, juce::sendNotificationSync);
        require(instance.getCurrentProgram() == 4, "Browser non collegato");
        click("undo");
        require(instance.getCurrentProgram() == 0, "Undo preset");
        click("redo");
        click("slotB");
        require(instance.getCurrentProgram() == 0, "Confronto B");
        click("slotA");
        require(instance.getCurrentProgram() == 4, "Confronto A");
        click("copyAB");
        click("slotB");
        require(instance.getCurrentProgram() == 4, "Copia A su B");
        auto* pad = get("trajectory");
        require(pad->keyPressed(juce::KeyPress(juce::KeyPress::upKey)), "Draw da tastiera");
        require(close(instance.bank.capture()[p::curve0], 1) && close(instance.bank.capture()[p::shape], 4),
                "Curva o selettore non aggiornati");
        click("undo");
        require(instance.getCurrentProgram() == 4, "Draw non annullato come gesto singolo");

        for (int i = 0; i < p::count; ++i)
        {
            if (i >= p::curve0 && i <= p::curve7) continue;
            auto* control = get(p::definitions[i].id);
            auto* tip = dynamic_cast<juce::SettableTooltipClient*>(control);
            require(control->getWantsKeyboardFocus() && control->getExplicitFocusOrder() > 0
                    && control->hasFocusOutline() && tip && tip->getTooltip().isNotEmpty(),
                    p::definitions[i].id);
        }

        auto* meters = dynamic_cast<ParallaxMeters*>(get("meters"));
        require(meters != nullptr, "Misuratori assenti");
        auto signal = instance.bank.capture();
        signal[p::monoCheck] = 1;
        instance.bank.apply(signal, false);
        juce::MidiBuffer midi;
        for (int block = 0; block < 30; ++block)
        {
            juce::AudioBuffer<float> buffer(2, 512);
            for (int i = 0; i < 512; ++i)
            {
                const double t = (512 * block + i) * juce::MathConstants<double>::twoPi / 48000;
                const float m = float(0.2 * std::sin(1500 * t)), s = float(0.05 * std::sin(3000 * t));
                buffer.setSample(0, i, m + s);
                buffer.setSample(1, i, m - s);
            }
            instance.processBlock(buffer, midi);
        }
        meters->refresh();
        require(meters->peakBin() == 64 && meters->getDescription().isNotEmpty(), "Spettro a 1500 Hz");
        require(std::abs(instance.inputRatio() + 12.0412f) < 0.1f, "Misura riferimento stereo");
        click("learn");
        require(instance.bank.capture()[p::referenceMatch] == 1
                && std::abs(instance.bank.capture()[p::referenceDb] + 12) < 0.2f, "Cattura del riferimento");
        click("slotA");

        #if JUCE_LINUX
        const auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();
        require(display != nullptr, "Schermo X11 assente");
        std::cout << "DPI virtuali " << display->dpi << '\n';
        if (juce::SystemStats::getEnvironmentVariable("GITHUB_ACTIONS", {}) == "true")
            require(display->dpi >= 170, "Schermo virtuale non HiDPI");
        editor.addToDesktop(0);
        editor.setVisible(true);
        #endif
        require(destination.createDirectory().wasOk(), "Cartella anteprime");
        for (int w : { 832, 1040, 1664 })
        {
            editor.setSize(w, w * 9 / 13);
            for (auto* child : editor.getChildren())
                if (child->getComponentID().isNotEmpty())
                    require(editor.getLocalBounds().expanded(1).contains(child->getBoundsInParent()),
                            "Controllo fuori finestra");
            const float zoom = w == 1040 ? 2.0f : 1.0f;
            const auto image = editor.createComponentSnapshot(editor.getLocalBounds(), true, zoom);
            require(image.getWidth() == int(w * zoom) && image.getHeight() == int(editor.getHeight() * zoom),
                    "Rasterizzazione HiDPI");
            if (zoom == 2)
            {
                juce::FileOutputStream stream(destination.getChildFile("Parallax-2x.png"));
                stream.setPosition(0);
                stream.truncate();
                require(stream.openedOk() && juce::PNGImageFormat().writeImageToStream(image, stream),
                        "Anteprima non salvata");
            }
        }
        #if JUCE_LINUX
        editor.setVisible(false);
        editor.removeFromDesktop();
        #endif
    }
}

int main(int argc, char** argv)
{
    try
    {
        juce::ScopedJuceInitialiser_GUI gui;
        require(argc == 2, "Percorso anteprime mancante");
        contrast();
        fifo();
        assist();
        hostRestoreOrder();
        bankAndAudio();
        userInterface(juce::File(argv[1]));
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
