#include "PluginEditor.h"
#include "Source/PluginProcessor.h"
#include "Source/VST2/Voicemeeter.h"

namespace p = parallax;
namespace u = parallax::ui;

namespace
{
    struct Row
    {
        p::Key key;
        int x, y, w;
        const char* help;
    };

    constexpr Row rows[] {
        { p::neuralStereo, 34, 109, 136, "Regola la decorrelazione con una rete locale a due bande." },
        { p::artifactGuard, 176, 109, 136, "Attenua le code degli all-pass e i picchi laterali sugli attacchi." },
        { p::liveMode, 564, 82, 125, "Usa gli inviluppi causali senza FFT del motore durante la performance." },
        { p::referenceTilt, 34, 143, 278, "Bilanciamento del Side sopra e sotto 1,8 kHz con Reference Match." },
        { p::lfeSend, 34, 195, 278, "Mandata filtrata al canale LFE delle uscite 5.1 e 7.1.2." },
        { p::monoCheck, 883, 19, 141, "Ascolta la media dei canali. Il goniometro resta in stereo." },
        { p::width, 34, 313, 278, "Regola la larghezza generata. A zero rimane il segnale di ingresso." },
        { p::mix, 34, 370, 278, "Miscela il segnale originale con il contributo laterale." },
        { p::outputGain, 34, 427, 278, "Guadagno dei due canali prima del limiter." },
        { p::bassMono, 34, 484, 278, "Protegge le frequenze basse dalla nuova componente laterale." },
        { p::transientPreserve, 34, 541, 278, "Riduce l'apertura sugli attacchi, conservandone la posizione." },
        { p::character, 34, 598, 278, "Scegli una cascata naturale, delicata o diffusa." },
        { p::fullAutoPan, 34, 658, 138, "Muove tutta la voce. Usa Rate, Pan Depth e Mix. Lascia 6,1 dB di margine." },
        { p::monoSafe, 182, 658, 130, "Riduce la larghezza quando la correlazione rimane bassa." },
        { p::spatialMode, 491, 277, 198, "Stereo classico, sorgente 3D, orbite 4D e 8D o scena Ambisonics in cuffia." },
        { p::azimuth, 359, 313, 158, "Direzione di partenza. Zero davanti, valori positivi verso sinistra." },
        { p::elevation, 531, 313, 158, "Altezza della sorgente. Zero sul piano orizzontale, valori positivi verso l'alto." },
        { p::motion, 359, 313, 158, "Alza Motion per ascoltare la traiettoria dello pseudo-stereo." },
        { p::panDepth, 531, 313, 158, "A 100% con Mix al massimo la voce arriva fino a un solo canale." },
        { p::depth, 359, 370, 158, "Escursione del movimento stereo o variazione di altezza in 8D." },
        { p::panReverse, 531, 380, 158, "Inverte la direzione di Full Auto Pan e delle orbite 4D e 8D." },
        { p::shape, 359, 427, 158, "Seleziona la forma del movimento. Draw usa i punti della curva." },
        { p::rateSync, 531, 427, 158, "Sincronizza il ciclo ai BPM. Senza tempo valido viene usato Rate." },
        { p::rate, 359, 484, 158, "Frequenza libera in Hz." },
        { p::phaseOffset, 531, 484, 158, "Sfasamento fra i due lati. A zero il movimento si annulla." },
        { p::lowMotion, 359, 541, 158, "Movimento sotto 1,8 kHz, filtrato da Bass Mono." },
        { p::highMotion, 531, 541, 158, "Movimento sopra 1,8 kHz." },
        { p::humanize, 359, 598, 330, "Varia la velocità all'interno di ciascun giro senza cambiare la durata." },
        { p::oneShot, 359, 658, 158, "Esegue un solo ciclo, poi si ferma." },
        { p::trigger, 531, 658, 158, "Riavvia il ciclo quando One Shot è attivo." },
        { p::autoMode, 737, 313, 79, "Riduce l'apertura sugli attacchi e sulle sorgenti già larghe." },
        { p::referenceMatch, 822, 313, 183, "Avvicina il rapporto Side/Mid al riferimento, rispettando le protezioni." },
        { p::referenceDb, 737, 356, 268, "Rapporto Side/Mid desiderato in dB. Impostalo a mano o acquisiscilo da uno stereo." }
    };

    void styleBox(juce::ComboBox& box)
    {
        box.setColour(juce::ComboBox::backgroundColourId, u::field);
        box.setColour(juce::ComboBox::outlineColourId, u::line);
        box.setColour(juce::ComboBox::focusedOutlineColourId, u::mint);
        box.setColour(juce::ComboBox::textColourId, u::text);
        box.setColour(juce::ComboBox::arrowColourId, u::mint);
    }

    void styleButton(juce::Button& button)
    {
        button.setColour(juce::TextButton::buttonColourId, u::line);
        button.setColour(juce::TextButton::buttonOnColourId, u::mint);
        button.setColour(juce::TextButton::textColourOffId, u::text);
        button.setColour(juce::TextButton::textColourOnId, u::ink);
    }
}

ParallaxEditor::ParallaxEditor(ParallaxProcessor& owner)
    : AudioProcessorEditor(owner), plugin(owner), edits(owner, owner.bank),
      pad(owner.parameters, edits), meters(owner)
{
    setOpaque(true);
    setFocusContainerType(juce::Component::FocusContainerType::keyboardFocusContainer);
    presets.setComponentID("presets");
    presets.setTitle("Preset di fabbrica");
    presets.setTooltip("Seleziona un preset. Init ripristina i parametri iniziali.");
    styleBox(presets);
    for (int i = 0; i < owner.getNumPrograms(); ++i)
        presets.addItem(owner.getProgramName(i), i + 1);
    presets.setTextWhenNothingSelected("Personalizzato");
    presets.setExplicitFocusOrder(++focusOrder);
    presets.setWantsKeyboardFocus(true);
    presets.setHasFocusOutline(true);
    addAndMakeVisible(presets);
    addChildComponent(presets.list);
    presets.onChange = [this]
    {
        const int index = presets.getSelectedId() - 1;
        if (juce::isPositiveAndBelow(index, plugin.getNumPrograms()))
        {
            edits.apply(plugin.bank.factory(index));
            status.setText(plugin.getProgramName(index), juce::dontSendNotification);
            refresh();
        }
    };
    const auto action = [this](juce::TextButton& button, const char* id, const char* tip, auto fn)
    {
        button.setComponentID(id);
        button.setTitle(tip);
        button.setTooltip(tip);
        button.setExplicitFocusOrder(++focusOrder);
        button.setWantsKeyboardFocus(true);
        button.setHasFocusOutline(true);
        styleButton(button);
        addAndMakeVisible(button);
        button.onClick = [this, fn] { fn(); refresh(); };
    };
    action(open, "openPreset", "Apri un preset XML", [this] { chooseFile(false); });
    action(save, "savePreset", "Salva i parametri in XML", [this] { chooseFile(true); });
    action(a, "slotA", "Ascolta la memoria A", [this] { edits.select(0); });
    action(b, "slotB", "Ascolta la memoria B", [this] { edits.select(1); });
    action(copy, "copyAB", "Copia la memoria attiva sull'altra", [this] { edits.copy(); });
    action(undo, "undo", "Annulla l'ultimo gesto", [this] { edits.undo(); });
    action(redo, "redo", "Ripeti il gesto annullato", [this] { edits.redo(); });
    for (const auto& row : rows)
        addParameter(row.key);
    action(learn, "learn", "Usa il rapporto Side/Mid dell'ingresso stereo", [this] { learnReference(); });
    livePanel.setClickingTogglesState(true);
    action(livePanel, "livePanel", "Alterna misuratori e controlli Live", [this] {
        showLivePanel(livePanel.getToggleState());
    });
    for (int i = 0; i < 4; ++i)
    {
        const auto number = juce::String(i + 1);
        auto& store = storeButtons[size_t(i)];
        auto& recall = sceneButtons[size_t(i)];
        store.setButtonText("Salva " + number);
        recall.setButtonText("Scena " + number);
        action(store, ("store" + number).toRawUTF8(), "Sovrascrivi la scena con le impostazioni correnti",
               [this, i] {
                   if (! plugin.performance.store(i))
                       status.setText("Salvataggio non disponibile", juce::dontSendNotification);
               });
        action(recall, ("scene" + number).toRawUTF8(), "Richiama la scena", [this, i] { plugin.performance.recall(i); });
    }
    action(midiInput, "midiInput", "Apri un ingresso MIDI locale o virtuale", [this] { chooseMidi(); });
    action(sync, "sync", "Collega o scollega la cartella sincronizzata dei quattro preset Live",
           [this] { chooseSyncFolder(); });
    oscPort.setComponentID("oscPort");
    oscPort.setTitle("Porta UDP per OSC locale");
    oscPort.setInputRestrictions(5, "0123456789");
    oscPort.setText(juce::String(plugin.performance.port() > 0 ? plugin.performance.port() : 9000));
    oscPort.setColour(juce::TextEditor::backgroundColourId, u::field);
    oscPort.setColour(juce::TextEditor::textColourId, u::text);
    oscPort.setExplicitFocusOrder(++focusOrder);
    addChildComponent(oscPort);
    action(osc, "osc", "Ricevi OSC da 127.0.0.1 sulla porta scelta", [this] {
        const int port = plugin.performance.port() ? 0 : oscPort.getText().getIntValue();
        if ((! plugin.performance.port() && port == 0) || ! plugin.performance.listen(port))
            status.setText("Porta OSC non disponibile", juce::dontSendNotification);
        updateConnections();
    });
    syncStatus.setColour(juce::Label::textColourId, u::soft);
    addChildComponent(syncStatus);
    showLivePanel(false);
    status.setTitle("Stato");
    status.setColour(juce::Label::textColourId, u::soft);
    status.setText("Riferimento in dB Side/Mid", juce::dontSendNotification);
    addAndMakeVisible(status);
    addAndMakeVisible(meters);
    pad.setExplicitFocusOrder(++focusOrder);
    addAndMakeVisible(pad);
    setResizable(true, true);
    setResizeLimits(832, 576, 1664, 1152);
    getConstrainer()->setFixedAspectRatio(double(u::width) / u::height);
    setSize(u::width, u::height);
    refresh();
    startTimerHz(30);
}

ParallaxEditor::~ParallaxEditor() { stopTimer(); }

void ParallaxEditor::showLivePanel(bool show)
{
    livePanel.setButtonText(show ? "Misuratori" : "Live / I/O");
    meters.setVisible(! show);
    for (int i = p::neuralStereo; i < p::count; ++i)
        controls[size_t(i)]->setVisible(show);
    for (auto& b : sceneButtons) b.setVisible(show);
    for (auto& b : storeButtons) b.setVisible(show);
    for (auto* b : { &sync, &midiInput, &osc }) b->setVisible(show);
    syncStatus.setVisible(show);
    oscPort.setVisible(show);
    if (show) updateConnections();
    repaint();
}

void ParallaxEditor::updateConnections()
{
    const auto& perf = plugin.performance;
    sync.setButtonText(perf.syncing() ? "Scollega" : "Cloud...");
    oscPort.setEnabled(perf.port() == 0);
    osc.setButtonText(perf.port() ? "Ferma OSC" : "Avvia OSC");
    midiInput.setButtonText(perf.midiId().isEmpty() ? "Scegli MIDI..." : "MIDI  /  " + perf.midiName());
}

void ParallaxEditor::chooseMidi()
{
    const auto devices = juce::MidiInput::getAvailableDevices();
    const auto current = plugin.performance.midiId();
    juce::PopupMenu menu;
    menu.addItem(1, "Disattivato", true, current.isEmpty());
    for (int i = 0; i < devices.size(); ++i)
        menu.addItem(i + 2, devices[i].name, true, devices[i].identifier == current);
    if (devices.isEmpty()) menu.addSectionHeader("Nessun dispositivo MIDI");
    const juce::Component::SafePointer<ParallaxEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(midiInput),
        [safe, devices](int choice)
        {
            if (! safe || ! choice) return;
            const auto id = choice == 1 ? juce::String() : devices[choice - 2].identifier;
            if (! safe->plugin.performance.selectMidi(id))
                safe->status.setText("Ingresso MIDI non disponibile", juce::dontSendNotification);
            safe->updateConnections();
        });
}

void ParallaxEditor::chooseSyncFolder()
{
    if (plugin.performance.syncing())
    {
        plugin.performance.connectFolder({});
        updateConnections();
        return;
    }
    chooser = std::make_unique<juce::FileChooser>("Seleziona la cartella sincronizzata dei preset Live");
    const juce::Component::SafePointer<ParallaxEditor> safe(this);
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
        [safe](const juce::FileChooser& dialog)
        {
            if (! safe || dialog.getResult() == juce::File()) return;
            if (! safe->plugin.performance.connectFolder(dialog.getResult()))
                safe->status.setText("Sincronizzazione non disponibile", juce::dontSendNotification);
            safe->updateConnections();
        });
}

void ParallaxEditor::enableVoicemeeter()
{
    voicemeeter.setComponentID("voicemeeter");
    voicemeeter.setTitle("Voicemeeter Banana B1 e B2");
    voicemeeter.setTooltip("Copia il filtro per Equalizer APO con le regolazioni attuali. Incollalo nella configurazione del bus.");
    voicemeeter.setExplicitFocusOrder(++focusOrder);
    voicemeeter.setWantsKeyboardFocus(true);
    voicemeeter.setHasFocusOutline(true);
    styleButton(voicemeeter);
    voicemeeter.setColour(juce::TextButton::textColourOffId, u::mint);
    voicemeeter.onClick = [this] { showVoicemeeterMenu(); };
    addAndMakeVisible(voicemeeter);
    resized();
}

void ParallaxEditor::showVoicemeeterMenu()
{
    juce::PopupMenu menu;
    menu.addItem(1, "Imposta Full Auto Pan per voce");
    menu.addSeparator();
    menu.addSectionHeader("Equalizer APO / Impostazioni attuali");
    menu.addItem(2, "Copia filtro per Out B1");
    menu.addItem(3, "Copia filtro per Out B2");
    const juce::Component::SafePointer<ParallaxEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(voicemeeter),
        [safe](int id)
        {
            if (! safe || id == 0) return;
            namespace vm = parallax::voicemeeter;
            if (id == 1)
            {
                safe->edits.apply(vm::voice(safe->plugin.bank));
                safe->refresh();
                safe->status.setText("Full Auto Pan / 0,25 Hz / -6,1 dB", juce::dontSendNotification);
                return;
            }
            const auto bus = id == 2 ? vm::Bus::b1 : vm::Bus::b2;
            juce::SystemClipboard::copyTextToClipboard(vm::filter(bus, safe->plugin));
            safe->status.setText(id == 2 ? "Filtro B1 copiato" : "Filtro B2 copiato", juce::dontSendNotification);
        });
}

void ParallaxEditor::addParameter(p::Key key)
{
    auto& state = plugin.parameters;
    const auto& d = p::definitions[key];
    if (key == p::character || key == p::rateSync || key == p::shape || key == p::spatialMode)
    {
        auto box = std::make_unique<juce::ComboBox>();
        box->addItemList(state.getParameter(d.id)->getAllValueStrings(), 1);
        styleBox(*box);
        choices[key] = std::make_unique<State::ComboBoxAttachment>(state, d.id, *box);
        controls[key] = std::move(box);
    }
    else if (d.low == 0 && d.high == 1 && d.step == 1)
    {
        auto button = std::make_unique<juce::TextButton>(d.name);
        button->setClickingTogglesState(true);
        styleButton(*button);
        buttons[key] = std::make_unique<State::ButtonAttachment>(state, d.id, *button);
        controls[key] = std::move(button);
    }
    else
    {
        auto slider = std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
        slider->setTextBoxStyle(juce::Slider::TextBoxRight, false, 74, 25);
        slider->setColour(juce::Slider::thumbColourId, u::mint);
        slider->setColour(juce::Slider::trackColourId, u::mint.darker(0.35f));
        slider->setColour(juce::Slider::backgroundColourId, u::line);
        slider->setColour(juce::Slider::textBoxTextColourId, u::text);
        slider->setColour(juce::Slider::textBoxBackgroundColourId, u::field);
        slider->setColour(juce::Slider::textBoxOutlineColourId, u::line);
        sliders[key] = std::make_unique<State::SliderAttachment>(state, d.id, *slider);
        slider->setTextValueSuffix(juce::String(" ") + d.unit);
        controls[key] = std::move(slider);
    }
    auto& component = *controls[key];
    component.setTitle(d.name);
    component.setComponentID(d.id);
    component.setExplicitFocusOrder(++focusOrder);
    component.setWantsKeyboardFocus(true);
    component.setHasFocusOutline(true);
    for (const auto& row : rows)
        if (key == row.key)
        {
            component.setDescription(juce::String::fromUTF8(row.help));
            if (auto* client = dynamic_cast<juce::SettableTooltipClient*>(&component))
                client->setTooltip(component.getDescription());
        }
    addAndMakeVisible(component);
}

void ParallaxEditor::refresh()
{
    const auto patch = plugin.bank.capture();
    const int selected = int(patch[p::spatialMode]);
    const bool foaIn = plugin.getTotalNumInputChannels() == 4;
    const auto out = plugin.getTotalNumOutputChannels();
    const int bed = out >= 6 ? out : 0;
    const bool foaOut = out == 4;
    if (mode != selected || decode != foaIn || encode != foaOut || bedChannels != bed)
    {
        mode = selected;
        decode = foaIn;
        encode = foaOut;
        bedChannels = bed;
        spatial = mode != 0 || decode || encode || bed != 0;
        for (auto k : { p::motion, p::panDepth, p::shape, p::phaseOffset, p::lowMotion,
                        p::highMotion, p::humanize, p::oneShot, p::trigger })
            controls[k]->setVisible(! spatial);
        for (auto k : { p::azimuth, p::elevation })
            controls[k]->setVisible(spatial && ! decode);
        for (auto k : { p::spatialMode, p::rate, p::rateSync, p::panReverse, p::depth })
            controls[k]->setVisible(! decode);
        pad.setVisible(! spatial);
        resized();
        repaint();
    }
    const bool rotating = mode == 2 || mode == 3;
    const bool fullPan = ! spatial && patch[p::fullAutoPan] > 0;
    for (auto k : { p::width, p::motion, p::transientPreserve, p::monoSafe, p::phaseOffset,
                    p::lowMotion, p::highMotion, p::autoMode, p::referenceMatch, p::referenceDb })
        controls[k]->setEnabled(! fullPan && ! encode && ! bed);
    for (auto k : { p::rate, p::rateSync, p::panReverse })
        controls[k]->setEnabled(! spatial || rotating);
    controls[p::depth]->setEnabled(! fullPan && (! spatial || mode == 3));
    controls[p::neuralStereo]->setEnabled(! spatial && ! fullPan);
    controls[p::artifactGuard]->setEnabled(! spatial && ! fullPan);
    controls[p::referenceTilt]->setEnabled(! spatial && ! fullPan);
    controls[p::lfeSend]->setEnabled(bed != 0);
    controls[p::fullAutoPan]->setEnabled(! spatial);
    controls[p::character]->setEnabled(! fullPan && ! spatial);
    controls[p::bassMono]->setEnabled(! fullPan && ((! encode && ! bed) || rotating));
    controls[p::monoCheck]->setEnabled(! encode && ! bed);
    learn.setEnabled(! fullPan && ! encode && ! decode && ! bed);
    if (livePanel.getToggleState())
    {
        for (int i = 0; i < 4; ++i) sceneButtons[size_t(i)].setEnabled(plugin.performance.hasScene(i));
        syncStatus.setText(plugin.performance.status(), juce::dontSendNotification);
    }
    const int active = edits.active();
    a.setToggleState(active == 0, juce::dontSendNotification);
    b.setToggleState(active == 1, juce::dontSendNotification);
    copy.setButtonText(active == 0 ? "A > B" : "B > A");
    undo.setEnabled(edits.canUndo());
    redo.setEnabled(edits.canRedo());
    if (displayedProgram < 0 || lastPatch != patch)
    {
        displayedProgram = plugin.bank.current() + 1;
        if (presets.getSelectedId() != displayedProgram)
            presets.setSelectedId(displayedProgram, juce::dontSendNotification);
        if (! spatial) pad.repaint();
    }
    const float turns = plugin.meters().orbitTurns.load(std::memory_order_relaxed);
    if (spatial && ! decode && (turns != lastTurns || lastPatch != patch))
        repaint(juce::Rectangle<float>(347, 483, 352, 210).transformedBy(scale).getSmallestIntegerContainer());
    lastTurns = turns;
    lastPatch = patch;
}

void ParallaxEditor::timerCallback()
{
    meters.refresh();
    refresh();
}

bool ParallaxEditor::keyPressed(const juce::KeyPress& key)
{
    if (! key.getModifiers().isCommandDown()) return false;
    const auto code = key.getKeyCode();
    if (code == 'Z' || code == 'z')
    {
        if (key.getModifiers().isShiftDown()) edits.redo();
        else edits.undo();
    }
    else if (code == 'Y' || code == 'y') edits.redo();
    else return false;
    refresh();
    return true;
}

void ParallaxEditor::chooseFile(bool saving)
{
    const auto location = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    chooser = std::make_unique<juce::FileChooser>(saving ? "Salva preset" : "Apri preset",
            saving ? location.getChildFile("Parallax.xml") : location, "*.xml");
    using Browser = juce::FileBrowserComponent;
    const auto flags = Browser::canSelectFiles | (saving ? Browser::saveMode | Browser::warnAboutOverwriting
                                                          : Browser::openMode);
    const auto current = plugin.bank.capture();
    chooser->launchAsync(flags, [safe = juce::Component::SafePointer<ParallaxEditor>(this), saving, current]
                         (const juce::FileChooser& dialog)
    {
        if (safe == nullptr) return;
        const auto file = dialog.getResult();
        if (file == juce::File()) return;
        juce::String info;
        if (saving)
        {
            if (! file.hasFileExtension("xml"))
                info = "Usa l'estensione .xml";
            else
                info = file.replaceWithText(p::Bank::encode(current)) ? "Preset salvato" : "Salvataggio fallito";
        }
        else
        {
            p::Patch values;
            if (file.getSize() > 0 && file.getSize() <= 65536 && p::Bank::decode(file.loadFileAsString(), values))
            {
                safe->edits.apply(values);
                info = file.getFileNameWithoutExtension();
            }
            else info = "Preset XML non valido";
        }
        safe->status.setText(info, juce::dontSendNotification);
        safe->refresh();
    });
}

void ParallaxEditor::learnReference()
{
    const float db = plugin.inputRatio();
    if (! std::isfinite(db))
    {
        status.setText("Serve un ingresso stereo attivo", juce::dontSendNotification);
        return;
    }
    auto patch = plugin.bank.capture();
    patch[p::referenceDb] = juce::jlimit(-42.0f, 0.0f, db);
    patch[p::referenceMatch] = 1;
    patch[p::referenceTilt] = plugin.inputTilt();
    edits.apply(patch);
    status.setText("Riferimento acquisito", juce::dontSendNotification);
}

int ParallaxEditor::rowY(p::Key key, int y) const noexcept
{
    return spatial && key == p::rate ? 427 : y;
}

void ParallaxEditor::resized()
{
    const auto factor = std::min(float(getWidth()) / u::width, float(getHeight()) / u::height);
    scale = juce::AffineTransform::scale(factor).translated((getWidth() - u::width * factor) / 2,
                                                           (getHeight() - u::height * factor) / 2);
    const auto place = [this](juce::Component& c, int x, int y, int w, int h)
    {
        c.setBounds(x, y, w, h);
        c.setTransform(scale);
    };
    place(presets, 185, 19, 186, 34);
    place(presets.list, 185, 56, 186, 8 + 32 * p::Bank::programs);
    place(open, 379, 19, 61, 34);
    place(save, 447, 19, 64, 34);
    place(a, 534, 19, 36, 34);
    place(b, 574, 19, 36, 34);
    place(copy, 615, 19, 64, 34);
    place(undo, 702, 19, 80, 34);
    place(redo, 789, 19, 73, 34);
    if (voicemeeter.isVisible()) place(voicemeeter, 878, 19, 146, 34);
    place(meters, 16, 73, 1008, 184);
    for (const auto& row : rows)
    {
        const auto key = row.key;
        if (buttons[key]) place(*controls[key], row.x, row.y, row.w, 34);
        else if (key == p::spatialMode) place(*controls[key], row.x, row.y, row.w, 29);
        else place(*controls[key], row.x, rowY(key, row.y) + 21, row.w, 29);
    }
    place(livePanel, 884, 275, 121, 30);
    for (int i = 0; i < 4; ++i)
    {
        place(sceneButtons[size_t(i)], 359 + 84 * i, 125, 78, 35);
        place(storeButtons[size_t(i)], 359 + 84 * i, 166, 78, 29);
    }
    place(sync, 359, 207, 108, 34);
    place(syncStatus, 471, 207, 217, 34);
    place(midiInput, 737, 111, 268, 34);
    place(oscPort, 737, 202, 97, 34);
    place(osc, 841, 202, 164, 34);
    place(learn, 737, 418, 268, 34);
    place(status, 734, 456, 276, 27);
    place(pad, 737, 527, 268, 135);
}

void ParallaxEditor::paint(juce::Graphics& g)
{
    g.fillAll(u::ink);
    g.addTransform(scale);
    for (int i = 0; i < 3; ++i)
    {
        juce::Path logo;
        logo.addEllipse(18, 19, 34, 34);
        const auto transform = juce::AffineTransform::scale(0.39f, 1, 35, 36)
                                .rotated((i - 1) * 0.72f, 35, 36);
        g.setColour(i == 1 ? u::text : u::mint);
        g.strokePath(logo, juce::PathStrokeType(1.7f), transform);
    }
    u::label(g, "Parallax", 63, 24, 114, u::text, 25);
    if (livePanel.getToggleState())
    {
        u::panel(g, 16, 73, 314, 184);
        u::panel(g, 341, 73, 367, 184);
        u::panel(g, 719, 73, 305, 184);
        u::label(g, "STEREO E MANDATE", 34, 82, 269, u::mint, 15);
        u::label(g, "SCENE LIVE", 359, 87, 190, u::copper, 15);
        u::label(g, "INGRESSO MIDI", 737, 82, 265, u::lilac, 15);
        u::label(g, "OSC    /    127.0.0.1", 737, 167, 265, u::lilac, 15);
    }
    u::panel(g, 16, 270, 314, 432);
    u::panel(g, 341, 270, 367, 432);
    u::panel(g, 719, 270, 305, 432);
    u::label(g, "SPAZIO E USCITA", 34, 282, 275, u::mint, 15);
    u::label(g, decode ? "AMBISONICS   /   DECODER HRTF" : "SPATIAL MODE", 359, 282, 310, u::copper, 15);
    u::label(g, "ASSISTENTE", 737, 282, 265, u::mint, 15);
    if (spatial) paintSpace(g);
    else
    {
        u::label(g, "TRAIETTORIA  /  DRAW", 737, 495, 265, u::lilac, 15);
        u::label(g, "Trascina o usa le frecce", 737, 670, 264, u::soft, 14);
    }
    for (const auto& row : rows)
        if (! buttons[row.key] && row.key != p::spatialMode && controls[row.key]->isVisible())
            u::label(g, p::definitions[row.key].name, row.x, rowY(row.key, row.y), row.w);
}

void ParallaxEditor::paintSpace(juce::Graphics& g)
{
    if (bedChannels)
    {
        u::label(g, bedChannels == 10 ? "BED ATMOS  /  7.1.2" : "SURROUND  /  5.1", 737, 495, 265, u::lilac, 15);
        u::label(g, "Uscita su diffusori della DAW", 737, 531, 268);
        u::label(g, "4D e 8D attivano le orbite.", 737, 565, 268, u::soft);
        u::label(g, "Altri modi: posizione fissa.", 737, 591, 268, u::soft);
        u::label(g, "Meter della coppia frontale.", 737, 635, 268, u::mint);
    }
    else
        u::label(g, encode ? "USCITA AMBIX  /  FOA" : "CUFFIE  /  HRTF", 737, 495, 265, u::lilac, 15);
    if (! bedChannels && (encode || decode || mode == 4))
    {
        u::label(g, encode ? "Uscita a quattro canali" : decode ? "Ingresso a quattro canali"
                                                             : "Scena interna di primo ordine", 737, 531, 268);
        u::label(g, "ACN / SN3D     W   Y   Z   X", 737, 558, 268, u::mint);
        u::label(g, encode ? "I meter mostrano W +/- Y/2." : "Sei diffusori virtuali in cuffia.", 737, 604, 268, u::soft);
        u::label(g, encode || decode ? "Mix a zero mantiene solo W." : "Mix a zero ripristina il dry.", 737, 631, 268, u::soft);
    }
    else if (! bedChannels)
    {
        u::label(g, mode == 3 ? "Orbita con variazione di altezza" : mode == 2 ? "Orbita orizzontale"
                                                                            : "Sorgente fissa", 737, 531, 268);
        u::label(g, "Azimuth positivo verso sinistra.", 737, 565, 268, u::soft);
        u::label(g, "Elevation positiva verso l'alto.", 737, 591, 268, u::soft);
        u::label(g, "Mono Safe protegge la somma.", 737, 635, 268, u::mint);
    }
    if (decode)
    {
        u::label(g, "Il bus della DAW definisce la scena.", 359, 330, 330);
        u::label(g, "W    Pressione omnidirezionale", 359, 408, 330, u::mint);
        u::label(g, "Y     Sinistra / destra", 359, 447, 330);
        u::label(g, "Z     Alto / basso", 359, 486, 330);
        u::label(g, "X     Davanti / dietro", 359, 525, 330);
        u::label(g, "Uscita stereo binaurale", 359, 629, 330, u::copper);
        return;
    }

    const auto patch = plugin.bank.capture();
    p::Controls c;
    c.azimuthDeg = patch[p::azimuth];
    c.elevationDeg = patch[p::elevation];
    c.depth = patch[p::depth] * 0.01f;
    c.orbit = mode == 2 || mode == 3 ? 1.0f : 0.0f;
    c.vertical = mode == 3 ? 1.0f : 0.0f;
    const auto d = p::Trajectory::position(c, plugin.meters().orbitTurns.load(std::memory_order_relaxed));
    const auto centre = juce::Justification::centred;
    u::label(g, "Davanti", 411, 487, 76, u::soft, 13, centre);
    u::label(g, "Dietro", 411, 667, 76, u::soft, 13, centre);
    u::label(g, "L", 352, 577, 16, u::soft, 13, centre);
    u::label(g, "R", 530, 577, 16, u::soft, 13, centre);
    u::label(g, "Alto", 582, 487, 76, u::soft, 13, centre);
    u::label(g, "Basso", 582, 667, 76, u::soft, 13, centre);
    g.setColour(u::line);
    g.drawEllipse(375, 514, 148, 148, 1.5f);
    g.drawEllipse(412, 551, 74, 74, 1);
    g.drawLine(375, 588, 523, 588);
    g.drawLine(449, 514, 449, 662);
    g.drawLine(620, 514, 620, 662, 2);
    g.drawLine(607, 588, 633, 588);
    g.setColour(u::mint);
    g.drawLine(449, 588, 449 - 74 * d.y, 588 - 74 * d.x, 2);
    g.fillEllipse(443 - 74 * d.y, 582 - 74 * d.x, 12, 12);
    g.setColour(u::copper);
    g.fillEllipse(614, 582 - 74 * d.z, 12, 12);
}
