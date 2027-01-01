#include "PluginEditor.h"
#include "ScenePanel.h"
#include "CalibrationPanel.h"
#include "ParallaxArtwork.h"
#include "Source/PluginProcessor.h"
#include "Source/VST2/Voicemeeter.h"

namespace p = parallax;
namespace u = parallax::ui;

namespace
{
    // Il grafico L/R è il cursore JUCE stesso, con un solo attachment
    // per trascinamento, testo, tastiera e automazione.
    class VoicePanSlider final : public juce::Slider
    {
    public:
        VoicePanSlider() : Slider(LinearHorizontal, TextBoxBelow)
        {
            setLookAndFeel(&appearance);
            setSliderSnapsToMousePosition(true);
        }

        ~VoicePanSlider() override { setLookAndFeel(nullptr); }

    private:
        struct Appearance final : juce::LookAndFeel_V4
        {
            juce::Slider::SliderLayout getSliderLayout(juce::Slider& slider) override
            {
                return { { 29, 0, std::max(0, slider.getWidth() - 58), 128 },
                         { slider.getWidth() / 2 - 42, 138, 84, 29 } };
            }

            void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float value,
                                  float, float, juce::Slider::SliderStyle, juce::Slider&) override
            {
                const float mid = x + w * 0.5f, cy = y + h * 0.5f;
                g.setColour(u::line);
                g.drawLine(float(x), cy, float(x + w), cy, 2);
                for (int i = -4; i <= 4; ++i)
                {
                    const float tx = mid + i * w / 8.0f;
                    const float tick = i % 2 == 0 ? 8.0f : 4.0f;
                    g.drawLine(tx, cy - tick, tx, cy + tick, 1.5f);
                }
                const auto colour = value > mid ? u::lilac : u::mint;
                g.setColour(colour);
                g.drawLine(mid, cy, value, cy, 3);
                g.fillEllipse(value - 7, cy - 7, 14, 14);
                g.setColour(colour.withAlpha(0.35f));
                g.drawEllipse(value - 12, cy - 12, 24, 24, 2);
            }
        } appearance;
    };

    struct Row
    {
        p::Key key;
        int x, y, w;
        const char* nameIt;
        const char* helpIt;
        const char* helpEn;
    };

    constexpr Row rows[] {
        { p::neuralStereo, 34, 109, 136, "Stereo neurale",
          "Regola la decorrelazione con una rete locale a due bande.",
          "A local two-band neural network adjusts decorrelation." },
        { p::artifactGuard, 176, 109, 136, "Anti-artefatti",
          "Attenua le code degli all-pass e i picchi laterali sugli attacchi.",
          "Reduce all-pass tails and Side peaks on transients." },
        { p::liveMode, 564, 82, 125, "Modalità live",
          "Usa gli inviluppi causali senza FFT del motore durante la performance.",
          "Use causal envelopes without the engine FFT for live performance." },
        { p::referenceTilt, 34, 143, 278, "Bilanciamento riferimento",
          "Bilanciamento del Side sopra e sotto 1,8 kHz con Adatta al riferimento.",
          "Reference Match balance between the Side bands above and below 1.8 kHz." },
        { p::lfeSend, 34, 195, 278, "Mandata LFE",
          "Mandata filtrata al canale LFE delle uscite 5.1 e 7.1.2.",
          "Filtered send to the LFE channel of 5.1 and 7.1.2 outputs." },
        { p::monoCheck, 743, 19, 96, "Prova mono",
          "Ascolta la media dei canali. Il goniometro resta in stereo.",
          "Listen to the channel average. The goniometer stays in stereo." },
        { p::fixedPan, 173, 275, 139, "Posizione fissa",
          "Sposta la voce in un punto fisso. Spegni per tornare agli effetti precedenti.",
          "Hold the voice at a fixed position. Switch off to return to the previous effects." },
        { p::voicePan, 359, 316, 330, "Posizione voce",
          "Da -100% a sinistra a +100% a destra. Doppio clic per il centro.",
          "From -100% on the left to +100% on the right. Double-click to centre." },
        { p::width, 34, 351, 278, "Larghezza",
          "Regola la larghezza generata. A zero rimane il segnale di ingresso.",
          "Adjust the generated width. At zero you hear only the input." },
        { p::mix, 34, 401, 278, "Mix",
          "Miscela il segnale originale con il contributo laterale.",
          "Blend the original signal with the generated Side signal." },
        { p::outputGain, 34, 451, 278, "Guadagno di uscita",
          "Guadagno dei due canali prima del limiter.",
          "Gain of both channels before the limiter." },
        { p::bassMono, 34, 501, 278, "Bassi mono",
          "Protegge le frequenze basse dalla nuova componente laterale.",
          "Keep the added Side signal out of the low frequencies." },
        { p::transientPreserve, 34, 551, 278, "Protezione transienti",
          "Riduce l'apertura sugli attacchi, conservandone la posizione.",
          "Reduce widening on attacks to preserve their position." },
        { p::character, 34, 601, 278, "Carattere",
          "Scegli una cascata naturale, delicata o diffusa.",
          "Choose a natural, soft or diffuse all-pass cascade." },
        { p::fullAutoPan, 34, 658, 138, "Pan automatico",
          "Muove tutta la voce. Usa Frequenza, Ampiezza pan e Mix. Lascia 6,1 dB di margine.",
          "Pan the entire voice using Rate, Pan Depth and Mix. Allow 6.1 dB of headroom." },
        { p::monoSafe, 182, 658, 130, "Protezione mono",
          "Riduce la larghezza quando la correlazione rimane bassa.",
          "Reduce width when correlation stays low." },
        { p::spatialMode, 491, 277, 198, "Modalità spaziale",
          "Stereo classico, sorgente 3D, orbite 4D e 8D o scena Ambisonics in cuffia.",
          "Classic stereo, a 3D source, 4D and 8D orbits, or an Ambisonics scene over headphones." },
        { p::azimuth, 359, 313, 158, "Azimut",
          "Direzione di partenza. Zero davanti, valori positivi verso sinistra.",
          "Initial direction. Zero is straight ahead, positive values point left." },
        { p::elevation, 531, 313, 158, "Elevazione",
          "Altezza della sorgente. Zero sul piano orizzontale, valori positivi verso l'alto.",
          "Source height. Zero is horizontal, positive values point up." },
        { p::motion, 359, 313, 158, "Movimento",
          "Alza Movimento per ascoltare la traiettoria dello pseudo-stereo.",
          "Increase Motion to hear the pseudo-stereo trajectory." },
        { p::panDepth, 531, 313, 158, "Ampiezza pan",
          "A 100% con Mix al massimo la voce arriva fino a un solo canale.",
          "At 100% with Mix all the way up, the voice can move fully to either side." },
        { p::depth, 359, 370, 158, "Profondità",
          "Escursione del movimento stereo o variazione di altezza in 8D.",
          "Amount of stereo motion or height variation in 8D." },
        { p::panReverse, 531, 380, 158, "Inverti direzione",
          "Inverte la direzione del pan automatico e delle orbite 4D e 8D.",
          "Reverse Full Auto Pan and the 4D and 8D orbits." },
        { p::shape, 359, 427, 158, "Forma",
          "Seleziona la forma del movimento. Disegno usa i punti della curva.",
          "Choose the motion shape. Draw uses the points on the curve." },
        { p::rateSync, 531, 427, 158, "Sincronizzazione",
          "Sincronizza il ciclo ai BPM. Senza tempo valido viene usata Frequenza.",
          "Sync the cycle to the tempo. Rate is used when no valid tempo is available." },
        { p::rate, 359, 484, 158, "Frequenza",
          "Frequenza libera in Hz.",
          "Free-running rate in Hz." },
        { p::phaseOffset, 531, 484, 158, "Sfasamento",
          "Sfasamento fra i due lati. A zero il movimento si annulla.",
          "Phase difference between the two sides. At zero, motion stops." },
        { p::lowMotion, 359, 541, 158, "Movimento bassi",
          "Movimento sotto 1,8 kHz, filtrato da Bassi mono.",
          "Motion below 1.8 kHz, filtered by Bass Mono." },
        { p::highMotion, 531, 541, 158, "Movimento alti",
          "Movimento sopra 1,8 kHz.",
          "Motion above 1.8 kHz." },
        { p::humanize, 359, 598, 330, "Umanizzazione",
          "Varia la velocità all'interno di ciascun giro senza cambiare la durata.",
          "Vary the speed within each cycle without changing its duration." },
        { p::oneShot, 359, 658, 158, "Ciclo singolo",
          "Esegue un solo ciclo, poi si ferma.",
          "Play one cycle and stop." },
        { p::trigger, 531, 658, 158, "Riavvia",
          "Riavvia il ciclo quando Ciclo singolo è attivo.",
          "Restart the cycle when One Shot is on." },
        { p::autoMode, 737, 313, 79, "Auto",
          "Riduce l'apertura sugli attacchi e sulle sorgenti già larghe.",
          "Reduce widening on transients and on sources that are already wide." },
        { p::referenceMatch, 822, 313, 183, "Adatta al riferimento",
          "Avvicina il rapporto Side/Mid al riferimento, rispettando le protezioni.",
          "Match the target Side/Mid ratio while keeping the safeguards active." },
        { p::referenceDb, 737, 356, 268, "Riferimento S/M",
          "Rapporto Side/Mid desiderato in dB. Impostalo a mano o acquisiscilo da uno stereo.",
          "Target Side/Mid ratio in dB. Set it manually or learn it from a stereo input." }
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

    juce::String sceneStatus(const p::SyncedScenes::Status& status, u::Strings tr)
    {
        using S = p::SyncedScenes::State;
        switch (status.state)
        {
            case S::local:       return tr("Memorie locali", "Local scenes");
            case S::reading:     return tr("Lettura in corso", "Reading scenes");
            case S::saving:      return tr("Salvataggio in corso", "Saving scenes");
            case S::synced:      return status.detail;
            case S::unavailable: return tr("Cartella non disponibile", "Folder unavailable");
            case S::invalidXml:  return tr("XML non valido: ", "Invalid XML: ") + status.detail;
            case S::conflict:    return tr("Conflitto nella scena ", "Conflict in scene ") + status.detail;
            case S::writeFailed: return tr("Scrittura non riuscita", "Write failed");
        }
        return {};
    }
}

struct ParallaxEditor::EditorLogo
{
    EditorLogo()
    {
        large = juce::ImageFileFormat::loadFrom(ParallaxArtwork::Parallaxicon_png,
                                                ParallaxArtwork::Parallaxicon_pngSize);
        jassert(large.isValid());
        // Riduci a passi per conservare i dettagli dell'icona anche alle scale più piccole.
        while (large.getWidth() > 256)
            large = large.rescaled(large.getWidth() / 2, large.getHeight() / 2,
                                   juce::Graphics::highResamplingQuality);
        small = large.rescaled(large.getWidth() / 2, large.getHeight() / 2,
                               juce::Graphics::highResamplingQuality);
    }

    juce::Image small, large;
};

ParallaxEditor::ParallaxEditor(ParallaxProcessor& owner, u::LanguagePreference& preferences)
    : AudioProcessorEditor(owner), plugin(owner), preference(preferences), edits(owner, owner.bank),
      pad(owner.parameters, edits), meters(owner)
{
    setOpaque(true);
    setFocusContainerType(juce::Component::FocusContainerType::keyboardFocusContainer);
    presets.setComponentID("presets");
    styleBox(presets);
    for (int i = 0; i < owner.getNumPrograms(); ++i)
        presets.addItem(owner.getProgramName(i), i + 1);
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
            const auto name = plugin.getProgramName(index);
            showStatus(name, name);
            refresh();
        }
    };
    const auto action = [this](juce::TextButton& button, const juce::String& id, auto fn)
    {
        button.setComponentID(id);
        button.setExplicitFocusOrder(++focusOrder);
        button.setWantsKeyboardFocus(true);
        button.setHasFocusOutline(true);
        styleButton(button);
        addAndMakeVisible(button);
        button.onClick = [this, fn] { fn(); refresh(); };
    };
    action(open, "openPreset", [this] { chooseFile(false); });
    action(save, "savePreset", [this] { chooseFile(true); });
    action(a, "slotA", [this] { edits.select(0); });
    action(b, "slotB", [this] { edits.select(1); });
    action(copy, "copyAB", [this] { edits.copy(); });
    action(undo, "undo", [this] { edits.undo(); });
    action(redo, "redo", [this] { edits.redo(); });
    language.setExplicitFocusOrder(++focusOrder);
    language.onChange = [this]
    {
        const auto id = language.getSelectedId();
        if (id != int(u::Language::english) && id != int(u::Language::italian)) return;
        if (! preference.select(static_cast<u::Language>(id)))
            showStatus("Lingua solo per questa sessione", "Language set for this session only");
    };
    addAndMakeVisible(language);
    for (const auto& row : rows)
    {
        addParameter(row.key);
        if (row.key == p::fixedPan)
        {
            const char* ids[] { "panLeft", "panCentre", "panRight" };
            for (int i = 0; i < 3; ++i)
                action(positions[size_t(i)], ids[i], [this, i] {
                    auto patch = plugin.bank.capture();
                    patch[p::voicePan] = float((i - 1) * 100);
                    patch[p::fixedPan] = 1;
                    patch[p::monoCheck] = 0;
                    edits.apply(patch);
                });
        }
    }
    action(learn, "learn", [this] { learnReference(); });
    livePanel.setClickingTogglesState(true);
    action(livePanel, "livePanel", [this] {
        showLivePanel(livePanel.getToggleState());
    });
    for (int i = 0; i < 4; ++i)
    {
        const auto number = juce::String(i + 1);
        auto& store = storeButtons[size_t(i)];
        auto& recall = sceneButtons[size_t(i)];
        action(store, "store" + number, [this, i] {
            if (! plugin.performance.store(i))
                showStatus("Salvataggio non disponibile", "Unable to save scene");
        });
        action(recall, "scene" + number, [this, i] { plugin.performance.recall(i); });
    }
    action(midiInput, "midiInput", [this] { chooseMidi(); });
    action(sync, "sync", [this] { chooseSyncFolder(); });
    oscPort.setComponentID("oscPort");
    oscPort.setInputRestrictions(5, "0123456789");
    oscPort.setText(juce::String(plugin.performance.port() > 0 ? plugin.performance.port() : 9000));
    oscPort.setColour(juce::TextEditor::backgroundColourId, u::field);
    oscPort.setColour(juce::TextEditor::textColourId, u::text);
    oscPort.setExplicitFocusOrder(++focusOrder);
    addChildComponent(oscPort);
    action(osc, "osc", [this] {
        const int port = plugin.performance.port() ? 0 : oscPort.getText().getIntValue();
        if ((! plugin.performance.port() && port == 0) || ! plugin.performance.listen(port))
            showStatus("Porta OSC non disponibile", "OSC port unavailable");
        updateConnections();
    });
    syncStatus.setColour(juce::Label::textColourId, u::soft);
    addChildComponent(syncStatus);
    showLivePanel(false);
    status.setComponentID("status");
    syncStatus.setComponentID("syncStatus");
    status.setColour(juce::Label::textColourId, u::soft);
    addAndMakeVisible(status);
    addAndMakeVisible(meters);
    calibration = std::make_unique<ParallaxCalibrationPanel>(owner.calibration, owner.bank, edits, styleButton);
    addChildComponent(*calibration);
    action(calibrate, "calibrate", [this] {
        calibration->setVisible(true);
        calibration->toFront(false);
    });
    scenePanel = std::make_unique<ParallaxScenePanel>(owner.parameters, owner.meters(), edits, styleButton);
    for (int i = p::sceneOn; i < p::count; ++i)
    {
        addParameter(p::Key(i));
        scenePanel->attach(p::Key(i), *controls[size_t(i)]);
    }
    action(sceneButton, "openStage", [this] {
        scenePanel->setVisible(true);
        scenePanel->toFront(false);
    });
    addChildComponent(*scenePanel);
    pad.setExplicitFocusOrder(++focusOrder);
    addAndMakeVisible(pad);
    languageChanged(preference.get());
    setResizable(true, true);
    setResizeLimits(832, 576, 1664, 1152);
    getConstrainer()->setFixedAspectRatio(double(u::width) / u::height);
    setSize(u::width, u::height);
    refresh();
    preference.addListener(*this);
    startTimerHz(30);
}

ParallaxEditor::~ParallaxEditor()
{
    stopTimer();
    preference.removeListener(*this);
}

void ParallaxEditor::showStatus(const juce::String& italian, const juce::String& english)
{
    statusIt = italian;
    statusEn = english;
    status.setText(tr.language == u::Language::english ? statusEn : statusIt, juce::dontSendNotification);
}

void ParallaxEditor::languageChanged(u::Language selected)
{
    tr.language = selected;
    language.setSelectedId(int(selected), juce::dontSendNotification);
    language.setTitle(tr("Impostazioni / Lingua", "Settings / Language"));
    language.setTooltip(tr("Scegli la lingua dell'editor", "Choose the editor language"));
    presets.setTitle(tr("Preset di fabbrica", "Factory presets"));
    presets.list.setTitle(presets.getTitle());
    presets.setTooltip(tr("Seleziona un preset. Init ripristina i parametri iniziali.",
                          "Select a preset. Init restores the default parameters."));
    presets.setTextWhenNothingSelected(tr("Personalizzato", "Custom"));
    const auto describe = [](juce::TextButton& button, const juce::String& name, const juce::String& tip)
    {
        button.setButtonText(name);
        button.setTitle(tip);
        button.setTooltip(tip);
    };
    describe(open, tr("Apri", "Open"), tr("Apri un preset XML", "Open an XML preset"));
    describe(save, tr("Salva", "Save"), tr("Salva i parametri in XML", "Save parameters as XML"));
    describe(a, "A", tr("Ascolta la memoria A", "Listen to slot A"));
    describe(b, "B", tr("Ascolta la memoria B", "Listen to slot B"));
    describe(copy, copy.getButtonText(), tr("Copia la memoria attiva sull'altra", "Copy the active slot to the other slot"));
    describe(undo, tr("Annulla", "Undo"), tr("Annulla l'ultimo gesto", "Undo the last change"));
    describe(redo, tr("Ripeti", "Redo"), tr("Ripeti il gesto annullato", "Redo the last change"));
    describe(positions[0], tr("Solo L", "Left only"), tr("Voce solo a sinistra", "Voice in the left channel only"));
    describe(positions[1], tr("Centro", "Centre"), tr("Voce al centro", "Centre the voice"));
    describe(positions[2], tr("Solo R", "Right only"), tr("Voce solo a destra", "Voice in the right channel only"));
    describe(learn, tr("Acquisisci riferimento", "Learn reference"),
             tr("Usa il rapporto Side/Mid dell'ingresso stereo", "Use the stereo input's Side/Mid ratio"));
    describe(livePanel, livePanel.getToggleState() ? tr("Misuratori", "Meters") : "Live / I/O",
             tr("Alterna misuratori e controlli Live", "Switch between meters and Live controls"));
    for (int i = 0; i < 4; ++i)
    {
        const auto n = juce::String(i + 1);
        describe(storeButtons[size_t(i)], tr("Salva ", "Store ") + n,
                 tr("Salva le impostazioni nella scena ", "Overwrite scene ") + n);
        describe(sceneButtons[size_t(i)], tr("Scena ", "Scene ") + n, tr("Richiama la scena ", "Recall scene ") + n);
    }
    describe(midiInput, midiInput.getButtonText(), tr("Apri un ingresso MIDI locale o virtuale",
                                                     "Open a local or virtual MIDI input"));
    describe(sync, sync.getButtonText(), tr("Collega o scollega la cartella sincronizzata dei quattro preset Live",
                                          "Connect or disconnect the synced folder for the four Live presets"));
    describe(osc, osc.getButtonText(), tr("Ricevi OSC da 127.0.0.1 sulla porta scelta",
                                        "Receive OSC from 127.0.0.1 on the selected port"));
    oscPort.setTitle(tr("Porta UDP per OSC locale", "UDP port for local OSC"));
    updateConnections();
    voicemeeter.setTitle(tr("Voicemeeter Banana B1 e B2", "Voicemeeter Banana B1 and B2"));
    voicemeeter.setTooltip(tr("Copia il filtro per Equalizer APO o EqualizerAPO-XT con le impostazioni attuali.",
                             "Copy the current filter for Equalizer APO or EqualizerAPO-XT."));
    status.setTitle(tr("Stato", "Status"));
    status.setText(selected == u::Language::english ? statusEn : statusIt, juce::dontSendNotification);
    syncStatus.setTitle(tr("Stato sincronizzazione", "Sync status"));
    syncStatus.setText(sceneStatus(plugin.performance.status(), tr), juce::dontSendNotification);
    pad.setLanguage(tr);
    meters.setLanguage(tr);
    scenePanel->setLanguage(tr);
    calibration->setLanguage(tr);
    describe(calibrate, tr("Calibra voce", "Calibrate voice"),
             tr("Analizza quattro secondi di voce e suggerisci le regolazioni", "Voice Calibration · Analyse four seconds of voice"));
    describe(sceneButton, tr("Scena 3D", "3D Scene"), tr("Apri regia e sorgenti vocali", "Open the stage and voice objects"));
    for (const auto& row : rows)
    {
        auto& control = *controls[row.key];
        control.setTitle(tr(row.nameIt, p::definitions[row.key].name));
        control.setDescription(tr(row.helpIt, row.helpEn));
        if (auto* client = dynamic_cast<juce::SettableTooltipClient*>(&control))
            client->setTooltip(control.getDescription());
        if (auto* button = dynamic_cast<juce::TextButton*>(&control))
            button->setButtonText(control.getTitle());
    }

    // Rinominare le voci in posizione lascia invariati ID, attachment e automazione.
    const auto translateChoices = [this, selected](p::Key key, const juce::StringArray& italian)
    {
        auto& box = static_cast<juce::ComboBox&>(*controls[key]);
        const int id = box.getSelectedId();
        const auto names = selected == u::Language::italian ? italian
                           : plugin.parameters.getParameter(p::definitions[key].id)->getAllValueStrings();
        jassert(names.size() == box.getNumItems());
        for (int i = 0; i < names.size(); ++i)
            box.changeItemText(i + 1, names[i]);
        box.setSelectedId(id, juce::dontSendNotification);
    };
    translateChoices(p::character, { "Naturale", "Morbido", "Diffuso" });
    translateChoices(p::rateSync, { "Libera", "1/1", "1/2", "1/4", "1/8", "1/16" });
    translateChoices(p::shape, { "Sinusoide", "Triangolo", "Quadra", "Casuale", "Disegno" });
    translateChoices(p::spatialMode, { "Stereo", "3D binaurale", "Orbita 4D", "Orbita 8D", "Ambisonics" });
    repaint();
}

void ParallaxEditor::showLivePanel(bool show)
{
    livePanel.setButtonText(show ? tr("Misuratori", "Meters") : "Live / I/O");
    meters.setVisible(! show);
    for (int i = p::neuralStereo; i <= p::lfeSend; ++i)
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
    sync.setButtonText(perf.syncing() ? tr("Scollega", "Disconnect") : "Cloud...");
    oscPort.setEnabled(perf.port() == 0);
    osc.setButtonText(perf.port() ? tr("Ferma OSC", "Stop OSC") : tr("Avvia OSC", "Start OSC"));
    midiInput.setButtonText(perf.midiId().isEmpty() ? tr("Scegli MIDI...", "Choose MIDI...") : "MIDI  /  " + perf.midiName());
}

void ParallaxEditor::chooseMidi()
{
    const auto devices = juce::MidiInput::getAvailableDevices();
    const auto current = plugin.performance.midiId();
    juce::PopupMenu menu;
    menu.addItem(1, tr("Disattivato", "Off"), true, current.isEmpty());
    for (int i = 0; i < devices.size(); ++i)
        menu.addItem(i + 2, devices[i].name, true, devices[i].identifier == current);
    if (devices.isEmpty()) menu.addSectionHeader(tr("Nessun dispositivo MIDI", "No MIDI devices"));
    const juce::Component::SafePointer<ParallaxEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(midiInput),
        [safe, devices](int choice)
        {
            if (! safe || ! choice) return;
            const auto id = choice == 1 ? juce::String() : devices[choice - 2].identifier;
            if (! safe->plugin.performance.selectMidi(id))
                safe->showStatus("Ingresso MIDI non disponibile", "MIDI input unavailable");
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
    chooser = std::make_unique<juce::FileChooser>(tr("Seleziona la cartella sincronizzata dei preset Live",
                                                    "Select the synced folder for Live presets"));
    const juce::Component::SafePointer<ParallaxEditor> safe(this);
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
        [safe](const juce::FileChooser& dialog)
        {
            if (! safe || dialog.getResult() == juce::File()) return;
            if (! safe->plugin.performance.connectFolder(dialog.getResult()))
                safe->showStatus("Sincronizzazione non disponibile", "Sync unavailable");
            safe->updateConnections();
        });
}

void ParallaxEditor::enableVoicemeeter()
{
    voicemeeter.setComponentID("voicemeeter");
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
    menu.addItem(1, tr("Imposta il pan automatico per voce", "Set up Full Auto Pan for voice"));
    menu.addSeparator();
    menu.addSectionHeader(tr("Equalizer APO / Impostazioni attuali", "Equalizer APO / Current settings"));
    menu.addItem(2, tr("Copia filtro per Out B1", "Copy filter for Out B1"));
    menu.addItem(3, tr("Copia filtro per Out B2", "Copy filter for Out B2"));
    menu.addSeparator();
    menu.addSectionHeader(tr("EqualizerAPO-XT / Percorso completo", "EqualizerAPO-XT / Full path"));
    menu.addItem(4, tr("Copia filtro XT per Out B1", "Copy XT filter for Out B1"));
    menu.addItem(5, tr("Copia filtro XT per Out B2", "Copy XT filter for Out B2"));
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
                safe->showStatus("Pan automatico / 0,25 Hz / -6,1 dB", "Full Auto Pan / 0.25 Hz / -6.1 dB");
                return;
            }
            const auto bus = id == 2 || id == 4 ? vm::Bus::b1 : vm::Bus::b2;
            juce::String library;
            if (id == 4 || id == 5)
            {
                // In un VST2 currentExecutableFile identifica il modulo, non l'host.
                const auto dll = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
                if (! dll.hasFileExtension("dll") || ! dll.existsAsFile())
                {
                    safe->showStatus("Percorso DLL non disponibile", "DLL path unavailable");
                    return;
                }
                library = dll.getFullPathName();
            }
            juce::SystemClipboard::copyTextToClipboard(vm::filter(bus, safe->plugin, library));
            const juce::String label = (library.isEmpty() ? juce::String() : juce::String("XT "))
                                     + (bus == vm::Bus::b1 ? "B1" : "B2");
            safe->showStatus("Filtro " + label + " copiato", label + " filter copied");
        });
}

void ParallaxEditor::addParameter(p::Key key)
{
    auto& state = plugin.parameters;
    const auto& d = p::definitions[key];
    if (key == p::character || key == p::rateSync || key == p::shape || key == p::spatialMode || key == p::scenePath
        || key == p::rotationMode || key == p::rotationDirection || key == p::multiMode || p::isCopyPath(key))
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
        std::unique_ptr<juce::Slider> slider;
        if (key == p::voicePan)
            slider = std::make_unique<VoicePanSlider>();
        else
        {
            slider = std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
            slider->setTextBoxStyle(juce::Slider::TextBoxRight, false, 74, 25);
        }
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
    component.setComponentID(d.id);
    component.setExplicitFocusOrder(++focusOrder);
    component.setWantsKeyboardFocus(true);
    component.setHasFocusOutline(true);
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
    const bool canPosition = ! foaIn && out == 2;
    calibrate.setEnabled(canPosition);
    if (! canPosition && calibration->isVisible()) calibration->dismiss();
    if (calibration->isVisible()) calibration->updateRouting(patch);
    sceneButton.setEnabled(canPosition);
    if (! canPosition) scenePanel->setVisible(false);
    if (scenePanel->isVisible()) scenePanel->update(patch);
    sceneButton.setToggleState(canPosition && (patch[p::sceneOn] || patch[p::voiceMotion]
                               || patch[p::multiMode] || patch[p::objectEngine] || patch[p::smartGuard]), juce::dontSendNotification);
    const bool hold = canPosition && patch[p::fixedPan] > 0;
    if (mode != selected || decode != foaIn || encode != foaOut || bedChannels != bed || fixed != hold)
    {
        mode = selected;
        decode = foaIn;
        encode = foaOut;
        bedChannels = bed;
        fixed = hold;
        spatial = mode != 0 || decode || encode || bed != 0;
        controls[p::fixedPan]->setEnabled(canPosition);
        controls[p::voicePan]->setVisible(fixed);
        for (auto& button : positions) button.setEnabled(canPosition);
        for (auto k : { p::motion, p::panDepth, p::shape, p::phaseOffset, p::lowMotion,
                        p::highMotion, p::humanize, p::oneShot, p::trigger })
            controls[k]->setVisible(! spatial && ! fixed);
        for (auto k : { p::azimuth, p::elevation })
            controls[k]->setVisible(spatial && ! decode && ! fixed);
        for (auto k : { p::spatialMode, p::rate, p::rateSync, p::panReverse, p::depth })
            controls[k]->setVisible(! decode && ! fixed);
        pad.setVisible(! spatial && ! fixed);
        resized();
        repaint();
    }
    const bool rotating = mode == 2 || mode == 3;
    // Come nel DSP, Smart Guard da solo non prende il posto del pan.
    const bool scenePosition = canPosition && (patch[p::sceneOn] || patch[p::voiceMotion] || patch[p::multiMode] || patch[p::objectEngine]);
    const bool fullPan = fixed || (! spatial && ! scenePosition && patch[p::fullAutoPan] > 0);
    for (int i = 0; i < 3; ++i)
        positions[size_t(i)].setToggleState(fixed && patch[p::voicePan] == float((i - 1) * 100),
                                            juce::dontSendNotification);
    controls[p::mix]->setEnabled(! fixed);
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
    controls[p::fullAutoPan]->setEnabled(! spatial && ! fixed && ! scenePosition);
    controls[p::character]->setEnabled(! fullPan && ! spatial);
    controls[p::bassMono]->setEnabled(! fullPan && ((! encode && ! bed) || rotating));
    controls[p::monoCheck]->setEnabled(! encode && ! bed);
    learn.setEnabled(! fullPan && ! encode && ! decode && ! bed);
    if (livePanel.getToggleState())
    {
        for (int i = 0; i < 4; ++i) sceneButtons[size_t(i)].setEnabled(plugin.performance.hasScene(i));
        syncStatus.setText(sceneStatus(plugin.performance.status(), tr), juce::dontSendNotification);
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
        if (fixed) repaint();
        else if (! spatial) pad.repaint();
    }
    const float turns = plugin.meters().orbitTurns.load(std::memory_order_relaxed);
    if (! fixed && spatial && ! decode && (turns != lastTurns || lastPatch != patch))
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
    if (key == juce::KeyPress::escapeKey && scenePanel->isVisible())
    {
        scenePanel->setVisible(false);
        return true;
    }
    if (key == juce::KeyPress::escapeKey && calibration->isVisible())
    {
        calibration->dismiss();
        return true;
    }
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
    const auto title = saving ? tr("Salva preset", "Save preset") : tr("Apri preset", "Open preset");
    chooser = std::make_unique<juce::FileChooser>(title, saving ? location.getChildFile("Parallax.xml") : location,
                                                  "*.xml");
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
        if (saving)
        {
            if (! file.hasFileExtension("xml"))
                safe->showStatus("Usa l'estensione .xml", "Use the .xml extension");
            else if (file.replaceWithText(p::Bank::encode(current)))
                safe->showStatus("Preset salvato", "Preset saved");
            else
                safe->showStatus("Salvataggio fallito", "Unable to save preset");
        }
        else
        {
            p::Patch values;
            if (file.getSize() > 0 && file.getSize() <= 65536 && p::Bank::decode(file.loadFileAsString(), values))
            {
                safe->edits.apply(values);
                const auto name = file.getFileNameWithoutExtension();
                safe->showStatus(name, name);
            }
            else safe->showStatus("Preset XML non valido", "Invalid XML preset");
        }
        safe->refresh();
    });
}

void ParallaxEditor::learnReference()
{
    const float db = plugin.inputRatio();
    if (! std::isfinite(db))
    {
        showStatus("Serve un ingresso stereo attivo", "An active stereo input is required");
        return;
    }
    auto patch = plugin.bank.capture();
    patch[p::referenceDb] = juce::jlimit(-42.0f, 0.0f, db);
    patch[p::referenceMatch] = 1;
    patch[p::referenceTilt] = plugin.inputTilt();
    edits.apply(patch);
    showStatus("Riferimento acquisito", "Reference captured");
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
    place(presets, 166, 19, 162, 34);
    place(presets.list, 166, 56, 162, 8 + 32 * p::Bank::programs);
    place(open, 334, 19, 54, 34);
    place(save, 394, 19, 54, 34);
    place(a, 458, 19, 32, 34);
    place(b, 494, 19, 32, 34);
    place(copy, 530, 19, 55, 34);
    place(undo, 595, 19, 70, 34);
    place(redo, 671, 19, 62, 34);
    if (voicemeeter.isVisible()) place(voicemeeter, 845, 19, 105, 34);
    place(language, 956, 19, 68, 34);
    place(meters, 16, 73, 1008, 184);
    place(*calibration, 16, 73, 1008, 184);
    for (int i = 0; i < 3; ++i)
        place(positions[size_t(i)], 34 + 95 * i, 314, 88, 31);
    for (const auto& row : rows)
    {
        const auto key = row.key;
        if (key == p::monoCheck && ! voicemeeter.isVisible()) place(*controls[key], 743, 19, 207, 34);
        else if (key == p::voicePan) place(*controls[key], row.x, row.y, row.w, 185);
        else if (buttons[key]) place(*controls[key], row.x, row.y, row.w, 34);
        else if (key == p::spatialMode) place(*controls[key], row.x, row.y, row.w, 29);
        else place(*controls[key], row.x, rowY(key, row.y) + 21, row.w, 29);
    }
    place(sceneButton, 822, 275, 93, 30);
    place(livePanel, 920, 275, 85, 30);
    place(*scenePanel, 16, 73, 1008, 629);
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
    place(learn, 737, 418, 145, 34);
    place(calibrate, 888, 418, 117, 34);
    place(status, 734, 456, 276, 27);
    place(pad, 737, 527, 268, 135);
}

void ParallaxEditor::paint(juce::Graphics& g)
{
    g.fillAll(u::ink);
    g.addTransform(scale);
    const juce::Rectangle<float> icon { 8, 10, 52, 52 };
    const auto pixels = icon.getWidth() * g.getInternalContext().getPhysicalPixelScaleFactor();
    g.drawImage(pixels <= logo->small.getWidth() ? logo->small : logo->large, icon);
    u::label(g, "Parallax", 60, 24, 103, u::text, 25);
    if (livePanel.getToggleState())
    {
        u::panel(g, 16, 73, 314, 184);
        u::panel(g, 341, 73, 367, 184);
        u::panel(g, 719, 73, 305, 184);
        u::label(g, tr("STEREO E MANDATE", "STEREO AND SENDS"), 34, 82, 269, u::mint, 15);
        u::label(g, tr("SCENE LIVE", "LIVE SCENES"), 359, 87, 190, u::copper, 15);
        u::label(g, tr("INGRESSO MIDI", "MIDI INPUT"), 737, 82, 265, u::lilac, 15);
        u::label(g, "OSC    /    127.0.0.1", 737, 167, 265, u::lilac, 15);
    }
    u::panel(g, 16, 270, 314, 432);
    u::panel(g, 341, 270, 367, 432);
    u::panel(g, 719, 270, 305, 432);
    u::label(g, tr("SPAZIO E USCITA", "SPACE AND OUTPUT"), 34, 282, 138, u::mint, 14);
    if (fixed)
        paintPosition(g);
    else if (decode)
        u::label(g, tr("AMBISONICS   /   DECODER HRTF", "AMBISONICS   /   HRTF DECODER"), 359, 282, 310, u::copper, 15);
    else
        u::label(g, tr("MODO SPAZIALE", "SPATIAL MODE"), 359, 282, 128, u::copper, 15);
    u::label(g, tr("ASSISTENTE", "ASSISTANT"), 737, 282, 265, u::mint, 15);
    if (! fixed && spatial) paintSpace(g);
    else if (! fixed)
    {
        u::label(g, tr("TRAIETTORIA  /  DISEGNO", "TRAJECTORY  /  DRAW"), 737, 495, 265, u::lilac, 15);
        u::label(g, tr("Trascina o usa le frecce", "Drag or use the arrow keys"), 737, 670, 264, u::soft, 14);
    }
    for (const auto& row : rows)
        if (! buttons[row.key] && row.key != p::spatialMode && row.key != p::voicePan && controls[row.key]->isVisible())
            u::label(g, controls[row.key]->getTitle(), row.x, rowY(row.key, row.y), row.w);
}

void ParallaxEditor::paintPosition(juce::Graphics& g)
{
    const auto centre = juce::Justification::centred;
    const auto right = juce::Justification::centredRight;
    const float pan = lastPatch[p::voicePan];
    u::label(g, tr("POSIZIONE VOCE", "VOICE PAN"), 359, 282, 330, u::copper, 15);
    g.setColour(u::field);
    g.fillRoundedRectangle(359, 316, 330, 185, 8);
    const auto where = pan == 0 ? tr("Centro", "Centre")
                     : pan < 0 ? tr("Sinistra", "Left") : tr("Destra", "Right");
    u::label(g, where, 374, 329, 300, u::text, 20, centre);
    u::label(g, "L", 368, 401, 40, u::mint, 15, centre);
    u::label(g, "0", 504, 401, 40, u::soft, 14, centre);
    u::label(g, "R", 640, 401, 40, u::lilac, 15, centre);

    // Quote di ampiezza impostate, indipendenti dal livello del microfono.
    const float ratio = (pan + 100) / 200;
    u::label(g, tr("Ripartizione L/R", "L/R distribution"), 359, 528, 330);
    const auto share = [](float percent) { return juce::String(percent, percent == std::round(percent) ? 0 : 1) + "%"; };
    u::label(g, "L   " + share((100 - pan) / 2), 359, 558, 150, u::mint, 17);
    u::label(g, share((100 + pan) / 2) + "   R", 539, 558, 150, u::lilac, 17, right);
    g.setColour(u::mint);
    g.fillRect(359.0f, 589.0f, 330 * (1 - ratio), 6.0f);
    g.setColour(u::lilac);
    g.fillRect(689.0f - 330 * ratio, 589.0f, 330 * ratio, 6.0f);
    if (lastPatch[p::monoCheck] > 0)
        u::label(g, tr("Prova mono attiva su entrambi i canali", "Mono Check is active on both channels"),
                 359, 627, 330, u::copper);
    else
    {
        u::label(g, tr("Trascina per spostare la voce.", "Drag the slider to position your voice."), 359, 627, 330, u::soft);
        u::label(g, tr("Doppio clic per tornare al centro.", "Double-click to return to the centre."), 359, 653, 330, u::soft);
    }
    u::label(g, tr("USCITA STEREO", "STEREO OUTPUT"), 737, 495, 265, u::lilac, 15);
    u::label(g, tr("La voce resta ferma.", "The voice stays in place."), 737, 530, 268);
    u::label(g, tr("Disattiva Posizione fissa", "Turn off Fixed Position"), 737, 564, 268, u::soft);
    u::label(g, tr("per riprendere gli effetti.", "to resume the previous effects."), 737, 588, 268, u::soft);
    u::label(g, tr("Per il pan completo lascia", "For hard panning, leave"), 737, 630, 268, u::mint);
    u::label(g, tr("6,1 dB di margine.", "6.1 dB of headroom."), 737, 654, 268, u::mint);
}

void ParallaxEditor::paintSpace(juce::Graphics& g)
{
    if (bedChannels)
    {
        u::label(g, bedChannels == 10 ? tr("BED ATMOS  /  7.1.2", "ATMOS BED  /  7.1.2") : "SURROUND  /  5.1",
                 737, 495, 265, u::lilac, 15);
        u::label(g, tr("Uscita su diffusori della DAW", "DAW speaker output"), 737, 531, 268);
        u::label(g, tr("4D e 8D attivano le orbite.", "4D and 8D enable orbits."), 737, 565, 268, u::soft);
        u::label(g, tr("Negli altri modi la sorgente è fissa.", "Other modes keep the source fixed."), 737, 591, 268, u::soft);
        u::label(g, tr("Misure della coppia frontale.", "Meters show the front pair."), 737, 635, 268, u::mint);
    }
    else
        u::label(g, encode ? tr("USCITA AMBIX  /  FOA", "AMBIX OUTPUT  /  FOA")
                           : tr("CUFFIE  /  HRTF", "HEADPHONES  /  HRTF"), 737, 495, 265, u::lilac, 15);
    if (! bedChannels && (encode || decode || mode == 4))
    {
        const auto scene = encode ? tr("Uscita a quattro canali", "Four-channel output")
                         : decode ? tr("Ingresso a quattro canali", "Four-channel input")
                                  : tr("Scena interna di primo ordine", "Internal first-order scene");
        u::label(g, scene, 737, 531, 268);
        u::label(g, "ACN / SN3D     W   Y   Z   X", 737, 558, 268, u::mint);
        u::label(g, encode ? tr("I misuratori mostrano W +/- Y/2.", "Meters show W +/- Y/2.")
                           : tr("Sei diffusori virtuali in cuffia.", "Six virtual speakers in headphones."),
                 737, 604, 268, u::soft);
        u::label(g, encode || decode ? tr("Mix a zero mantiene solo W.", "At zero Mix, only W is heard.")
                                     : tr("Mix a zero ripristina il dry.", "At zero Mix, you hear the dry signal."),
                 737, 631, 268, u::soft);
    }
    else if (! bedChannels)
    {
        const auto orbit = mode == 3 ? tr("Orbita con variazione di altezza", "Orbit with varying height")
                         : mode == 2 ? tr("Orbita orizzontale", "Horizontal orbit")
                                     : tr("Sorgente fissa", "Fixed source");
        u::label(g, orbit, 737, 531, 268);
        u::label(g, tr("Azimut positivo verso sinistra.", "Positive azimuth points left."), 737, 565, 268, u::soft);
        u::label(g, tr("Elevazione positiva verso l'alto.", "Positive elevation points up."), 737, 591, 268, u::soft);
        u::label(g, tr("Somma mono protetta.", "Mono Safe protects the mono sum."), 737, 635, 268, u::mint);
    }
    if (decode)
    {
        u::label(g, tr("Il bus della DAW definisce la scena.", "The DAW bus defines the scene."), 359, 330, 330);
        u::label(g, tr("W    Pressione omnidirezionale", "W    Omnidirectional pressure"), 359, 408, 330, u::mint);
        u::label(g, tr("Y     Sinistra / destra", "Y     Left / right"), 359, 447, 330);
        u::label(g, tr("Z     Alto / basso", "Z     Up / down"), 359, 486, 330);
        u::label(g, tr("X     Davanti / dietro", "X     Front / back"), 359, 525, 330);
        u::label(g, tr("Uscita stereo binaurale", "Binaural stereo output"), 359, 629, 330, u::copper);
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
    u::label(g, tr("Davanti", "Front"), 411, 487, 76, u::soft, 13, centre);
    u::label(g, tr("Dietro", "Back"), 411, 667, 76, u::soft, 13, centre);
    u::label(g, "L", 352, 577, 16, u::soft, 13, centre);
    u::label(g, "R", 530, 577, 16, u::soft, 13, centre);
    u::label(g, tr("Alto", "Up"), 582, 487, 76, u::soft, 13, centre);
    u::label(g, tr("Basso", "Down"), 582, 667, 76, u::soft, 13, centre);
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
