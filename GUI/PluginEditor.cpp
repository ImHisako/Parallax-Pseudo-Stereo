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
        { p::monoCheck, 883, 19, 141, "Ascolta la media dei canali. Il goniometro resta in stereo." },
        { p::width, 34, 313, 278, "Regola la larghezza generata. A zero rimane il segnale di ingresso." },
        { p::mix, 34, 370, 278, "Miscela il segnale originale con il contributo laterale." },
        { p::outputGain, 34, 427, 278, "Guadagno dei due canali prima del limiter." },
        { p::bassMono, 34, 484, 278, "Protegge le frequenze basse dalla nuova componente laterale." },
        { p::transientPreserve, 34, 541, 278, "Riduce l'apertura sugli attacchi, conservandone la posizione." },
        { p::character, 34, 598, 278, "Scegli una cascata naturale, delicata o diffusa." },
        { p::fullAutoPan, 34, 658, 138, "Muove tutta la voce. Usa Rate, Pan Depth e Mix. Lascia 6,1 dB di margine." },
        { p::monoSafe, 182, 658, 130, "Riduce la larghezza quando la correlazione rimane bassa." },
        { p::motion, 359, 313, 158, "Alza Motion per ascoltare la traiettoria dello pseudo-stereo." },
        { p::panDepth, 531, 313, 158, "A 100% con Mix al massimo la voce arriva fino a un solo canale." },
        { p::depth, 359, 370, 158, "Escursione del movimento dello pseudo-stereo." },
        { p::panReverse, 531, 380, 158, "Inverte la direzione di Full Auto Pan." },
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
    voicemeeter.onClick = [this]
    {
        juce::PopupMenu menu;
        menu.addItem(1, "Imposta Full Auto Pan per voce");
        menu.addSeparator();
        menu.addSectionHeader("Equalizer APO / Impostazioni attuali");
        menu.addItem(2, "Copia filtro per Out B1");
        menu.addItem(3, "Copia filtro per Out B2");
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(voicemeeter),
            [safe = juce::Component::SafePointer<ParallaxEditor>(this)](int id)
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
    };
    addAndMakeVisible(voicemeeter);
    resized();
}

void ParallaxEditor::addParameter(p::Key key)
{
    auto& state = plugin.parameters;
    const auto& d = p::definitions[key];
    if (key == p::character || key == p::rateSync || key == p::shape)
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
    const bool fullPan = plugin.parameters.getRawParameterValue("fullAutoPan")->load() > 0;
    for (auto k : { p::width, p::motion, p::depth, p::bassMono, p::transientPreserve, p::monoSafe,
                    p::character, p::phaseOffset, p::lowMotion, p::highMotion, p::autoMode,
                    p::referenceMatch, p::referenceDb })
        controls[k]->setEnabled(! fullPan);
    learn.setEnabled(! fullPan);
    const int active = edits.active();
    a.setToggleState(active == 0, juce::dontSendNotification);
    b.setToggleState(active == 1, juce::dontSendNotification);
    copy.setButtonText(active == 0 ? "A > B" : "B > A");
    undo.setEnabled(edits.canUndo());
    redo.setEnabled(edits.canRedo());
    const int program = plugin.bank.current() + 1;
    if (presets.getSelectedId() != program)
        presets.setSelectedId(program, juce::dontSendNotification);
    pad.repaint();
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
    edits.apply(patch);
    status.setText("Riferimento acquisito", juce::dontSendNotification);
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
        else place(*controls[key], row.x, row.y + 21, row.w, 29);
    }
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
    u::panel(g, 16, 270, 314, 432);
    u::panel(g, 341, 270, 367, 432);
    u::panel(g, 719, 270, 305, 432);
    u::label(g, "SPAZIO E USCITA", 34, 282, 275, u::mint, 15);
    u::label(g, "MOVIMENTO", 359, 282, 310, u::copper, 15);
    u::label(g, "ASSISTENTE", 737, 282, 265, u::mint, 15);
    u::label(g, "TRAIETTORIA  /  DRAW", 737, 495, 265, u::lilac, 15);
    u::label(g, "Trascina o usa le frecce", 737, 670, 264, u::soft, 14);
    for (const auto& row : rows)
        if (! buttons[row.key])
            u::label(g, p::definitions[row.key].name, row.x, row.y, row.w);
}
