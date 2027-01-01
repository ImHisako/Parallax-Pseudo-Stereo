#include "GUI/PluginEditor.h"
#include "Source/PluginProcessor.h"
#include "Source/VST2/Voicemeeter.h"
#include <chrono>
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
            for (int version : { 1, 2, 3, 4, 5, 6, 7 })
            {
                auto legacy = juce::parseXML(xml);
                legacy->setAttribute("version", version);
                const int first = version == 1 ? p::fullAutoPan : version == 2 ? p::spatialMode
                                : version == 3 ? p::neuralStereo : version == 4 ? p::fixedPan
                                : version == 5 ? p::sceneOn : version == 6 ? p::rotationMode : p::multiMode;
                for (int k = first; k < p::count; ++k)
                    legacy->removeAttribute(p::definitions[k].id);
                saved[p::spatialMode] = 4;
                require(p::Bank::decode(legacy->toString(), saved) && saved == copy, "Preset non migrato");
            }
            for (auto invalid : { xml.replace("width=", "missing="), xml.replace("version=\"8\"", "version=\"10\""),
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

    void voicemeeterExport()
    {
        namespace vm = parallax::voicemeeter;
        ParallaxProcessor instance;
        auto patch = vm::voice(instance.bank);
        patch[p::width] = 137;
        patch[p::outputGain] = -9;
        instance.bank.apply(patch, false);
        juce::MemoryBlock state;
        instance.getStateInformation(state);
        const auto data = juce::Base64::toBase64(state.getData(), state.getSize());
        const auto dll = juce::String("D:\\Audio Plug-ins\\Citt") + juce::String::charToString(0xe0)
                       + "\\Parallax custom.dll";
        for (auto bus : { vm::Bus::b1, vm::Bus::b2 })
        {
            const auto classic = vm::filter(bus, instance);
            const auto xt = vm::filter(bus, instance, dll);
            const auto line = "VSTPlugin: Library Parallax.dll ChunkData " + data;
            require(classic.contains(line), "Formato APO classico modificato");
            require(xt == classic.replace(line, "VSTPlugin: Library \"" + dll + "\" ChunkData \"" + data + "\""),
                    "Percorso o stato errato nel filtro XT");
        }
        juce::MemoryBlock after;
        instance.getStateInformation(after);
        require(after == state, "Esportazione Voicemeeter modifica la sessione");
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
            if (! alreadyActive)
            {
                reopened.prepareToPlay(48000, 128);
                juce::MemoryBlock provisional;
                reopened.getStateInformation(provisional);
                require(close(reopened.bank.capture()[p::width], 100), "Notifica del preset al setActive VST3");
                ParallaxProcessor snapshot;
                snapshot.setStateInformation(provisional.getData(), int(provisional.getSize()));
                require(close(snapshot.bank.capture()[p::width], 145), "Programma iniziale non serializzato");
            }
            if (session)
                reopened.setStateInformation(state.getData(), int(state.getSize()));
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

    void quickPresets()
    {
        ParallaxProcessor instance;
        auto patch = instance.bank.capture();
        patch[p::spatialMode] = 3;
        patch[p::width] = 127;
        instance.bank.apply(patch, false);
        ParallaxEditor editor(instance);
        auto* browser = dynamic_cast<juce::ComboBox*>(editor.findChildWithID("presets"));
        auto* list = editor.findChildWithID("presetList");
        require(browser && list && browser->getSelectedId() == 0, "Stato Personalizzato");
        browser->showPopup();
        require(list->isVisible() && list->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey))
                && ! list->isVisible() && instance.bank.current() < 0, "Annullamento del menu");

        const auto closeWithClick = [&](int x)
        {
            const auto before = instance.bank.capture();
            const auto selected = browser->getSelectedId();
            browser->showPopup();
            require(list->isVisible(), "Riapertura del menu preset");
            const juce::Point<float> point(float(x), browser->getHeight() / 2.0f);
            const auto now = juce::Time::getCurrentTime();
            const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(), point,
                                         juce::ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0,
                                         browser, browser, now, point, now, 1, false);
            browser->mouseDown(event);
            browser->mouseUp(event);
            require(! list->isVisible() && ! browser->isPopupActive()
                    && browser->getSelectedId() == selected && instance.bank.capture() == before,
                    "Il secondo clic deve chiudere il menu senza modifiche");
        };
        closeWithClick(30);
        closeWithClick(browser->getWidth() - 16);
        auto* undo = editor.findChildWithID("undo");
        require(undo && ! undo->isEnabled(), "Chiusura aggiunta alla cronologia");

        // Nessuna attesa o iterazione del message loop fra apertura e scelta.
        std::array<double, 128> times {};
        using Clock = std::chrono::steady_clock;
        for (size_t n = 0; n < times.size(); ++n)
        {
            const int index = 7 - int(n % p::Bank::programs);
            auto* row = dynamic_cast<juce::TextButton*>(list->findChildWithID("preset" + juce::String(index)));
            require(row && row->getButtonText() == instance.getProgramName(index), "Voce del menu");
            const auto start = Clock::now();
            browser->showPopup();
            row->onClick();
            times[n] = std::chrono::duration<double, std::micro>(Clock::now() - start).count();
            require(! list->isVisible() && browser->getSelectedId() == index + 1
                    && instance.bank.current() == index, "Richiamo ritardato del preset");
        }
        std::sort(times.begin(), times.end());
        std::cout << "PRESET_OK changes=" << times.size() << " median_us=" << times[64]
                  << " p99_us=" << times[126] << '\n';
        browser->showPopup();
        require(list->keyPressed(juce::KeyPress(juce::KeyPress::downKey))
                && list->keyPressed(juce::KeyPress(juce::KeyPress::returnKey))
                && instance.bank.current() == 1, "Scelta da tastiera");
        closeWithClick(30);
        require(editor.keyPressed(juce::KeyPress('Z', juce::ModifierKeys::commandModifier, 'Z'))
                && instance.bank.current() == 0, "Annullamento del preset in un unico gesto");
    }

    void languageSettings(const juce::File& destination)
    {
        juce::TemporaryFile file;
        using Language = u::Language;
        u::LanguagePreference preference(file.getFile());
        require(preference.get() == Language::italian, "Lingua iniziale");
        ParallaxProcessor instance;
        auto patch = instance.bank.capture();
        patch[p::width] = 123;
        patch[p::shape] = 4;
        patch[p::character] = 2;
        instance.bank.apply(patch, false);
        {
            ParallaxEditor editor(instance, preference);
            editor.enableVoicemeeter();
            ParallaxProcessor second;
            ParallaxEditor other(second, preference);
            const auto get = [&](const char* id)
            {
                auto* c = editor.findChildWithID(id);
                require(c != nullptr, id);
                return c;
            };
            const auto button = [&](const char* id) -> juce::TextButton&
            {
                auto* b = dynamic_cast<juce::TextButton*>(get(id));
                require(b != nullptr, id);
                return *b;
            };
            const auto box = [&](const char* id) -> juce::ComboBox&
            {
                auto* c = dynamic_cast<juce::ComboBox*>(get(id));
                require(c != nullptr, id);
                return *c;
            };
            const auto preview = [&](const char* name)
            {
                const auto image = editor.createComponentSnapshot(editor.getLocalBounds());
                juce::FileOutputStream stream(destination.getChildFile(name));
                stream.setPosition(0);
                stream.truncate();
                require(stream.openedOk() && juce::PNGImageFormat().writeImageToStream(image, stream),
                        "Anteprima lingua");
            };
            auto& selector = box("language");
            require(selector.getNumItems() == 2 && selector.getText() == "Italiano"
                    && selector.getWantsKeyboardFocus() && selector.hasFocusOutline()
                    && selector.getTitle().contains("Impostazioni"), "Menu lingua");
            require(box("presets").getTextWhenNothingSelected() == "Personalizzato"
                    && box("shape").getText() == "Disegno" && box("character").getText() == "Diffuso"
                    && button("openPreset").getButtonText() == "Apri", "Testi italiani");
            for (int w : { 832, 1040, 1664 })
            {
                editor.setSize(w, w * 9 / 13);
                const auto vm = get("voicemeeter")->getBoundsInParent();
                require(! vm.intersects(get("monoCheck")->getBoundsInParent())
                        && ! vm.intersects(selector.getBoundsInParent())
                        && editor.getLocalBounds().contains(selector.getBoundsInParent()), "Barra VST2");
            }
            editor.setSize(1040, 720);
            preview("Parallax-IT.png");
            button("panRight").onClick();
            require(button("panRight").getToggleState() && get("voicePan")->isVisible()
                    && instance.bank.capture()[p::voicePan] == 100 && instance.bank.capture()[p::fixedPan] == 1
                    && ! get("motion")->isVisible() && ! get("fullAutoPan")->isEnabled(), "Solo R");
            preview("Parallax-Right.png");
            button("undo").onClick();
            require(instance.bank.capture() == patch && ! get("voicePan")->isVisible()
                    && ! button("undo").isEnabled(), "Annullamento del pan in un unico gesto");
            button("learn").onClick();
            struct Changes final : juce::AudioProcessorListener
            {
                int count = 0;
                void audioProcessorParameterChanged(juce::AudioProcessor*, int, float) override { ++count; }
                void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails&) override { ++count; }
                void audioProcessorParameterChangeGestureBegin(juce::AudioProcessor*, int) override { ++count; }
                void audioProcessorParameterChangeGestureEnd(juce::AudioProcessor*, int) override { ++count; }
            } changes;
            juce::MemoryBlock before, after;
            instance.getStateInformation(before);
            instance.addListener(&changes);
            selector.setSelectedId(int(Language::english), juce::sendNotificationSync);
            instance.removeListener(&changes);
            instance.getStateInformation(after);
            require(changes.count == 0 && before == after && instance.bank.capture() == patch && ! button("undo").isEnabled()
                    && button("redo").isEnabled() && box("presets").getSelectedId() == 0,
                    "Il cambio lingua modifica stato, parametri o cronologia");
            require(selector.getText() == "English" && selector.getTitle().contains("Settings")
                    && box("presets").getTextWhenNothingSelected() == "Custom"
                    && button("voicemeeter").getTooltip().contains("Copy")
                    && button("openPreset").getButtonText() == "Open"
                    && button("learn").getButtonText() == "Learn reference"
                    && static_cast<juce::Label*>(get("status"))->getText().contains("stereo input")
                    && get("trajectory")->getDescription().startsWith("Point")
                    && get("meters")->getDescription().startsWith("Correlation")
                    && get("width")->getDescription().startsWith("Adjust")
                    && other.findChildWithID("width")->getTitle() == "Width", "Traduzione degli editor aperti");
            require(box("shape").getText() == "Draw" && box("shape").getSelectedId() == 5
                    && box("character").getText() == "Diffuse" && box("rateSync").getText() == "Free"
                    && box("spatialMode").getItemText(3) == "8D Orbit", "Voci dei menu inglesi");
            preview("Parallax-EN.png");
            auto& live = button("livePanel");
            live.setToggleState(true, juce::dontSendNotification);
            live.onClick();
            require(button("scene1").getButtonText() == "Scene 1" && live.getButtonText() == "Meters"
                    && button("osc").getButtonText() == "Start OSC"
                    && static_cast<juce::Label*>(get("syncStatus"))->getText() == "Local scenes",
                    "Pannello Live inglese");
            box("presets").setSelectedId(3, juce::sendNotificationSync);
            selector.setSelectedId(int(Language::italian), juce::sendNotificationSync);
            require(box("presets").getText() == "Vocal Wide" && get("width")->getTitle() == "Larghezza"
                    && live.getButtonText() == "Misuratori" && button("scene1").getButtonText() == "Scena 1"
                    && button("osc").getButtonText() == "Avvia OSC"
                    && static_cast<juce::Label*>(get("syncStatus"))->getText() == "Memorie locali",
                    "Ripristino italiano con Live aperto");
            button("undo").onClick();
            require(instance.bank.capture() == patch && button("redo").isEnabled(), "Cronologia dopo cambio lingua");
            selector.setSelectedId(int(Language::english), juce::sendNotificationSync);
            require(button("redo").isEnabled() && file.getFile().loadFileAsString() == "en",
                    "Preferenza non salvata o cronologia persa");
            button("panLeft").onClick();
            require(button("panLeft").getButtonText() == "Left only" && instance.bank.capture()[p::voicePan] == -100,
                    "Solo L dal pannello Live");
            button("panCentre").onClick();
            require(instance.bank.capture()[p::voicePan] == 0 && instance.bank.capture()[p::fixedPan] == 1,
                    "Posizione centrale");
            auto* slider = dynamic_cast<juce::Slider*>(get("voicePan"));
            require(slider && slider->isVisible(), "Cursore della posizione");
            for (float x : { 29.0f, 165.0f, 301.0f })
            {
                const juce::Point<float> pt(x, 64.0f);
                const auto now = juce::Time::getCurrentTime();
                const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(), pt,
                                             juce::ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0,
                                             slider, slider, now, pt, now, 1, false);
                slider->mouseDown(event);
                slider->mouseUp(event);
                require(instance.bank.capture()[p::voicePan] == (x - 165) * 100 / 136,
                        "Il cursore non segue la posizione del clic");
            }
            slider->setValue(-35, juce::sendNotificationSync);
            require(instance.bank.capture()[p::voicePan] == -35, "Posizione intermedia");
            p::Patch saved;
            require(p::Bank::decode(p::Bank::encode(instance.bank.capture()), saved)
                    && saved[p::fixedPan] == 1 && saved[p::voicePan] == -35, "Preset posizione fissa");
            live.setToggleState(false, juce::dontSendNotification);
            live.onClick();
            require(slider->isVisible() && get("fixedPan")->isVisible(), "Posizione persa chiudendo Live");
            preview("Parallax-Position.png");
            auto* hold = instance.parameters.getParameter("fixedPan");
            hold->setValueNotifyingHost(0);
            button("slotA").onClick();
            require(! slider->isVisible() && get("motion")->isVisible() && instance.bank.capture()[p::shape] == 4,
                    "Ripristino dei controlli stereo");
            auto* stage = get("scenePanel");
            const auto openStage = [&] { button("openStage").onClick(); };
            const auto stageButton = [&](const char* id) -> juce::TextButton&
            {
                auto* b = dynamic_cast<juce::TextButton*>(stage->findChildWithID(id));
                require(b != nullptr, id);
                return *b;
            };
            const auto beforeStage = instance.bank.capture();
            openStage();
            require(stage->isVisible() && instance.bank.capture() == beforeStage, "Apertura scena distruttiva");
            auto& reactive = stageButton("voiceMotion");
            auto& objects = stageButton("objectEngine");
            require(! reactive.getToggleState() && ! objects.getToggleState(), "Scena attiva di default");
            reactive.setToggleState(true, juce::sendNotificationSync);
            require(instance.bank.capture()[p::voiceMotion] == 1 && instance.bank.capture()[p::objectEngine] == 0,
                    "Movimento vocale indipendente");
            objects.setToggleState(true, juce::sendNotificationSync);
            reactive.setToggleState(false, juce::sendNotificationSync);
            require(instance.bank.capture()[p::voiceMotion] == 0 && instance.bank.capture()[p::objectEngine] == 1,
                    "Spegnimento del solo movimento");
            stageButton("source1").onClick();
            require(stage->findChildWithID("objAPitch")->isVisible() && ! stage->findChildWithID("mainAz")->isVisible(),
                    "Selettore oggetti");
            openStage();
            preview("Parallax-Scene-EN.png");
            stageButton("source0").onClick();
            auto scene = instance.bank.capture();
            scene[p::sceneOn] = scene[p::voiceMotion] = scene[p::smartGuard] = 1;
            scene[p::scenePath] = 5;
            instance.bank.apply(scene, false);
            preference.select(Language::italian);
            openStage();
            require(reactive.getButtonText() == "Movimento vocale" && stage->findChildWithID("stageCurve")->isVisible(),
                    "Etichette e traiettoria della scena");
            for (int w : { 832, 1040, 1664 })
            {
                editor.setSize(w, w * 9 / 13);
                require(editor.getLocalBounds().contains(stage->getBoundsInParent()), "Scena fuori finestra");
                for (auto* child : stage->getChildren())
                    if (child->isVisible())
                        require(stage->getLocalBounds().contains(child->getBounds()), "Controllo scena fuori finestra");
            }
            editor.setSize(1040, 720);
            preview("Parallax-Scene-IT.png");
            const auto point = juce::Point<float>(515, 220);
            const auto now = juce::Time::getCurrentTime();
            juce::MouseEvent drag(juce::Desktop::getInstance().getMainMouseSource(), point,
                                  juce::ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0, stage, stage, now, point, now, 1, false);
            stage->mouseDown(drag);
            stage->mouseUp(drag);
            require(instance.bank.capture()[p::mainAz] < 0 && instance.bank.capture()[p::mainDist] > 2, "Trascinamento 3D");
            button("undo").onClick();
            require(instance.bank.capture() == scene, "Annullamento del gesto 3D");
            stageButton("closeStage").onClick();
            require(! stage->isVisible() && instance.bank.capture() == scene, "Chiusura scena distruttiva");
            preference.select(Language::english);
        }
        u::LanguagePreference loaded(file.getFile());
        ParallaxEditor reopened(instance, loaded);
        require(reopened.findChildWithID("width")->getTitle() == "Width", "Lingua dopo riapertura");
        require(file.getFile().replaceWithText("??")
                && u::LanguagePreference(file.getFile()).get() == Language::italian, "Preferenza non valida");
        u::LanguagePreference blocked(file.getFile().getChildFile("language.txt"));
        require(! blocked.select(Language::english) && blocked.get() == Language::english,
                "Lingua temporanea con cartella non scrivibile");
    }

    void rotationAndCalibration(const juce::File& destination)
    {
        ParallaxProcessor instance;
        instance.setRateAndBufferSizeDetails(48000, 128);
        instance.prepareToPlay(48000, 128);
        const auto initial = instance.bank.capture();
        using Status = p::VoiceCalibration::Status;
        const auto click = [](juce::Component& parent, const char* id)
        {
            auto* b = dynamic_cast<juce::TextButton*>(parent.findChildWithID(id));
            require(b && b->isEnabled(), id);
            b->onClick();
        };
        {
            ParallaxEditor editor(instance);
            click(editor, "calibrate");
            auto& panel = *editor.findChildWithID("calibrationPanel");
            require(panel.isVisible() && ! panel.findChildWithID("applyCalibration")->isEnabled(),
                    "Applica prima dell'analisi");
            click(panel, "startCalibration");
            click(panel, "closeCalibration");
            require(instance.calibration.status() == Status::idle, "Chiusura calibrazione");
            click(editor, "calibrate");
            click(panel, "startCalibration");
        }
        // Quattro secondi di segnale con editor chiuso, processore identico
        // in parallelo per escludere variazioni del segnale da analizzare.
        ParallaxProcessor reference;
        reference.setRateAndBufferSizeDetails(48000, 128);
        reference.prepareToPlay(48000, 128);
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> a(2,128), b(2,128);
        for (int n = 0; n < 1500; ++n)
        {
            for (int i = 0; i < 128; ++i)
            {
                const float v = 0.12f * std::sin(0.021f * (128 * n + i));
                for (int ch = 0; ch < 2; ++ch) a.setSample(ch, i, v);
            }
            b.makeCopyOf(a);
            instance.processBlock(a, midi);
            reference.processBlock(b, midi);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 128; ++i)
                    require(a.getSample(ch, i) == b.getSample(ch, i), "Calibrazione non trasparente");
        }
        require(instance.calibration.status() == Status::ready && instance.bank.capture() == initial,
                "Analisi senza conferma");
        ParallaxEditor editor(instance);
        const auto picture = [&](const char* file)
        {
            juce::FileOutputStream stream(destination.getChildFile(file));
            stream.setPosition(0);
            stream.truncate();
            require(juce::PNGImageFormat().writeImageToStream(editor.createComponentSnapshot(editor.getLocalBounds()), stream),
                    "Anteprima calibrazione e rotazione");
        };
        click(editor, "calibrate");
        auto& panel = *editor.findChildWithID("calibrationPanel");
        picture("Parallax-Calibration.png");
        const auto v = instance.calibration.suggestion();
        click(panel, "applyCalibration");
        auto applied = instance.bank.capture();
        require(close(applied[p::width], float(v.width)) && close(applied[p::motion], float(v.motion))
                && close(applied[p::bassMono], float(v.bass)) && close(applied[p::transientPreserve], float(v.transient))
                && applied[p::monoSafe] && ! panel.isVisible(), "Applicazione calibrazione");
        click(editor, "calibrate"); // aggiornamento della cronologia
        click(panel, "closeCalibration");
        click(editor, "undo");
        require(instance.bank.capture() == initial, "Annullamento unico calibrazione");
        auto voice = initial;
        voice[p::sceneOn] = 1;
        voice[p::rotationMode] = 6;
        instance.bank.apply(voice, false);
        click(editor, "calibrate");
        click(panel, "startCalibration");
        for (int n = 0; n < 1500; ++n)
        {
            for (int i = 0; i < 128; ++i)
                for (int ch = 0; ch < 2; ++ch)
                    a.setSample(ch, i, 0.1f * std::sin(0.021f * (128 * n + i)));
            instance.processBlock(a, midi);
        }
        click(editor, "calibrate");
        require(panel.getDescription().contains("Hz") && panel.getDescription().contains("3D"), "Calibrazione scena");
        click(panel, "applyCalibration");
        applied = instance.bank.capture();
        require(applied[p::rotationMode] == 6 && applied[p::motion] == initial[p::motion]
                && close(applied[p::sceneRate], (8 + instance.calibration.suggestion().motion) * 0.01f),
                "Velocita suggerita per il Vortice");
        for (auto k : { p::sceneOn, p::objectEngine, p::voiceMotion, p::smartGuard })
        {
            auto patch = initial;
            patch[p::fullAutoPan] = patch[k] = 1;
            patch[p::rotationMode] = 3;
            instance.bank.apply(patch, false);
            click(editor, "openStage");
            auto& stage = *editor.findChildWithID("scenePanel");
            require(stage.findChildWithID("rotationTurns")->isVisible()
                    && ! stage.findChildWithID("scenePath")->isVisible(), "Controlli Giri multipli");
            if (k == p::sceneOn) picture("Parallax-Rotation.png");
            click(stage, "closeStage");
            for (auto id : { "width", "bassMono", "transientPreserve", "monoSafe" })
                require(editor.findChildWithID(id)->isEnabled() == (k != p::smartGuard), "Precedenza Full Auto Pan");
        }
        instance.bank.apply(initial, false);
        click(editor, "openStage");
        auto& stage = *editor.findChildWithID("scenePanel");
        click(stage, "multiView");
        require(instance.bank.capture() == initial, "La sola apertura di Multi-Voice ha cambiato il suono");
        auto& modes = dynamic_cast<juce::ComboBox&>(*stage.findChildWithID("multiMode"));
        require(modes.isVisible() && modes.getNumItems() == 9, "Selettore Multi-Voice");
        modes.setSelectedItemIndex(4, juce::sendNotificationSync);
        auto group = instance.bank.capture();
        require(group[p::multiMode] == 4 && group[p::objectEngine] == 0, "Multi-Voice senza Object Engine");
        group[p::multiCount] = 8;
        group[p::fullAutoPan] = 1;
        instance.bank.apply(group, false);
        click(editor, "openStage");
        click(stage, "source8");
        require(stage.findChildWithID("objHPath")->isVisible() && stage.findChildWithID("objHTilt")->isEnabled()
                && ! stage.findChildWithID("objHSpeed")->isEnabled() && ! stage.findChildWithID("objHAz")->isEnabled()
                && editor.findChildWithID("width")->isEnabled(), "Controlli copia H sincronizzata");
        for (int n = 0; n < 180; ++n)
        {
            a.clear();
            instance.processBlock(a, midi);
            instance.meters().drain([](const auto&) {});
        }
        require(instance.meters().sceneDistance[8].load() > 0
                && std::abs(instance.meters().scenePosition[25].load()) > 0.01f, "Posizione copia H");
        picture("Parallax-Multi.png");
        group[p::multiAuto] = group[p::multiSync] = 0;
        group[p::objHPath] = 4;
        group[p::objHTilt] = 45;
        p::Patch saved {};
        require(p::Bank::decode(p::Bank::encode(group), saved) && saved == group, "Preset Multi-Voice");
        instance.bank.apply(group, false);
        click(editor, "openStage");
        require(stage.findChildWithID("stageCurve")->isVisible() && stage.findChildWithID("objHSpeed")->isEnabled()
                && stage.findChildWithID("objHAz")->isEnabled(), "Controlli copia H libera");
        modes.setSelectedItemIndex(7, juce::sendNotificationSync);
        click(editor, "openStage");
        require(! stage.findChildWithID("source3")->isEnabled() && ! stage.findChildWithID("objBPath")->isEnabled()
                && stage.findChildWithID("objBPitch")->isEnabled(), "Vincoli Mirror Motion");
        modes.setSelectedItemIndex(0, juce::sendNotificationSync);
        click(editor, "openStage");
        click(stage, "multiView");
        require(stage.findChildWithID("objectEngine")->isEnabled() && ! modes.isVisible(), "Ritorno alla scena");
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
            auto* control = i < p::sceneOn ? get(p::definitions[i].id)
                : get("scenePanel")->findChildWithID(p::definitions[i].id);
            require(control != nullptr, p::definitions[i].id);
            auto* tip = dynamic_cast<juce::SettableTooltipClient*>(control);
            const bool focus = i == p::lfeSend ? ! control->isEnabled() : control->getWantsKeyboardFocus();
            require(focus && control->getExplicitFocusOrder() > 0
                    && control->hasFocusOutline() && tip && tip->getTooltip().isNotEmpty(),
                    p::definitions[i].id);
        }

        auto* meters = dynamic_cast<ParallaxMeters*>(get("meters"));
        require(meters != nullptr, "Misuratori assenti");
        auto* space = dynamic_cast<juce::ComboBox*>(get("spatialMode"));
        require(space && space->getNumItems() == 5, "Selettore Spatial Mode");
        space->setSelectedItemIndex(3, juce::sendNotificationSync);
        auto spatial = instance.bank.capture();
        require(spatial[p::spatialMode] == 3, "Selettore 8D");
        spatial[p::azimuth] = -115;
        spatial[p::elevation] = 42;
        p::Patch saved;
        require(p::Bank::decode(p::Bank::encode(spatial), saved) && saved == spatial, "Preset 8D");
        click("undo");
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
        auto* panel = dynamic_cast<juce::TextButton*>(get("livePanel"));
        require(panel && ! get("neuralStereo")->isVisible(), "Pannello Live iniziale");
        panel->setToggleState(true, juce::dontSendNotification);
        click("livePanel");
        require(get("neuralStereo")->isVisible() && ! meters->isVisible(), "Apertura Live");
        click("store1");
        require(instance.performance.hasScene(0), "Scena non memorizzata");
        {
            const auto view = editor.createComponentSnapshot(editor.getLocalBounds());
            juce::FileOutputStream stream(destination.getChildFile("Parallax-Live.png"));
            stream.setPosition(0);
            stream.truncate();
            require(stream.openedOk() && juce::PNGImageFormat().writeImageToStream(view, stream),
                    "Anteprima Live non salvata");
        }
        panel->setToggleState(false, juce::dontSendNotification);
        click("livePanel");
        require(! get("neuralStereo")->isVisible() && meters->isVisible(), "Chiusura Live");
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
        ParallaxProcessor scene;
        scene.bank.apply(spatial, false);
        ParallaxEditor orbit(scene);
        require(orbit.findChildWithID("azimuth")->isVisible() && orbit.findChildWithID("elevation")->isVisible()
                && ! orbit.findChildWithID("motion")->isVisible()
                && ! orbit.findChildWithID("fullAutoPan")->isEnabled(), "Pannello 8D");
        const auto image = orbit.createComponentSnapshot(orbit.getLocalBounds());
        juce::FileOutputStream stream(destination.getChildFile("Parallax-8D.png"));
        stream.setPosition(0);
        stream.truncate();
        require(stream.openedOk() && juce::PNGImageFormat().writeImageToStream(image, stream),
                "Anteprima 8D non salvata");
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
        voicemeeterExport();
        hostRestoreOrder();
        bankAndAudio();
        quickPresets();
        userInterface(juce::File(argv[1]));
        languageSettings(juce::File(argv[1]));
        rotationAndCalibration(juce::File(argv[1]));
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
