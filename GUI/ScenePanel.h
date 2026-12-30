#pragma once
#include "DrawPad.h"
#include "Source/MeterFeed.h"
#include "DSP/VoiceScene.h"

class ParallaxScenePanel final : public juce::Component
{
    using Key = parallax::Key;
    using Point = juce::Point<float>;
    using Patch = parallax::Patch;

public:
    ParallaxScenePanel(parallax::State& parameters, parallax::MeterFeed& feed, parallax::EditSession& history,
                       void (*style)(juce::Button&))
        : state(parameters), meters(feed), edits(history), drawing(state, edits, false)
    {
        setComponentID("scenePanel");
        setOpaque(true);
        setFocusContainerType(FocusContainerType::keyboardFocusContainer);
        const auto init = [&](juce::TextButton& b, const juce::String& id)
        {
            style(b);
            b.setComponentID(id);
            b.setWantsKeyboardFocus(true);
            b.setHasFocusOutline(true);
            addAndMakeVisible(b);
        };
        init(close, "closeStage");
        close.setBounds(888, 9, 120, 35);
        close.onClick = [this] { finish(); setVisible(false); };
        for (int i = 0; i < 4; ++i)
        {
            auto& tab = tabs[size_t(i)];
            init(tab, "source" + juce::String(i));
            tab.setBounds(669 + 82 * i, 77, 75, 32);
            tab.setColour(juce::TextButton::buttonOnColourId, colour(i));
            tab.onClick = [this, i] { select(i); };
        }
        drawing.setComponentID("stageCurve");
        addChildComponent(drawing);
    }

    ~ParallaxScenePanel() override { finish(); }

    void visibilityChanged() override
    {
        if (! isVisible()) finish();
    }

    void attach(Key k, juce::Component& c)
    {
        widgets[k] = &c;
        addAndMakeVisible(c);
    }

    void setLanguage(parallax::ui::Strings value)
    {
        using namespace parallax;
        tr = value;
        setTitle(tr("Scena vocale", "Voice stage"));
        close.setButtonText(tr("Chiudi", "Close"));
        close.setTitle(close.getButtonText());
        drawing.setLanguage(tr);
        for (int i = 0; i < 4; ++i)
        {
            auto& b = tabs[size_t(i)];
            b.setButtonText(i ? juce::String::charToString(juce::juce_wchar('A' + i - 1)) : tr("Voce", "Voice"));
            b.setTitle(tr("Sorgente ", "Source ") + b.getButtonText());
        }
        static constexpr const char* names[] = {
            "Scena 3D", "Voice Object Engine", "Movimento vocale", "Protezione adattiva",
            "Traiettoria", "Velocità", "Dimensione", "Fuoco", "Doppler",
            "Volume → apertura", "Tono → altezza", "Brillantezza → pan", "Ritmo → velocità"
        };
        static constexpr const char* it[] = { "Azimut", "Altezza", "Distanza", "Volume", "Ritardo", "Intonazione", "Orbita" };
        static constexpr const char* en[] = { "Azimuth", "Elevation", "Distance", "Level", "Delay", "Pitch", "Orbit" };
        for (int i = sceneOn; i < count; ++i)
        {
            const auto idx = size_t(i);
            auto& c = *widgets[idx];
            const int field = i < objAAz ? i - mainAz : (i - objAAz) % 7;
            const auto name = i == sceneOn ? tr("Voce 3D", "3D Voice")
                            : i < mainAz ? tr(names[i - sceneOn], definitions[idx].name) : tr(it[field], en[field]);
            c.setTitle(name);
            auto tip = name;
            if (i == sceneOn) tip = tr("Posiziona la voce principale in cuffia.", "Place the main voice over headphones.");
            if (i == objectEngine) tip = tr("Aggiungi le copie A, B e C.", "Add copies A, B and C.");
            if (i == voiceMotion) tip = tr("Muovi la voce in base al parlato, anche con Scena 3D spenta.",
                                          "Move the voice in response to speech even if 3D Scene is off.");
            if (i == smartGuard) tip = tr("Controlla il Side in tre bande, anche in Stereo.",
                                         "Control generated Side in three bands, including Stereo.");
            if (i >= levelDrive && i <= pulseDrive)
                tip += tr(". Zero disattiva il collegamento. Valori negativi lo invertono.",
                          ". Set zero to disable the link or use negative values to reverse it.");
            if (auto* b = dynamic_cast<juce::TextButton*>(&c)) b->setButtonText(name);
            if (auto* client = dynamic_cast<juce::SettableTooltipClient*>(&c)) client->setTooltip(tip);
        }
        auto& menu = static_cast<juce::ComboBox&>(*widgets[scenePath]);
        const int chosen = menu.getSelectedId();
        const juce::StringArray paths = tr.language == ui::Language::italian
            ? juce::StringArray { "Fissa", "Orbita", "Otto", "Spirale", "Deriva", "Disegno" }
            : state.getParameter("scenePath")->getAllValueStrings();
        for (int i = 0; i < paths.size(); ++i) menu.changeItemText(i + 1, paths[i]);
        menu.setSelectedId(chosen, juce::dontSendNotification);
        select(selected);
    }

    void update(const Patch& next)
    {
        using namespace parallax;
        const bool changed = patch != next;
        patch = next;
        if (changed) select(selected);
        if (changed || next[sceneOn] || next[voiceMotion] || next[objectEngine])
            repaint(0, 60, 640, 380);
    }

    void paint(juce::Graphics& g) override
    {
        using namespace parallax;
        namespace u = parallax::ui;
        g.fillAll(u::ink);
        u::panel(g, 0, 60, 640, 378);
        u::panel(g, 652, 60, 356, 378);
        u::panel(g, 0, 450, 1008, 179);
        u::label(g, tr("SCENA 3D", "3D SCENE"), 0, 16, 105, u::mint, 17);
        u::label(g, tr("TRAIETTORIA", "TRAJECTORY"), 20, 465, 190, u::mint, 15);
        u::label(g, tr("MOVIMENTO CONTROLLATO DALLA VOCE", "VOICE-CONTROLLED MOVEMENT"),
                 355, 465, 505, u::lilac, 15);
        u::label(g, patch[voiceMotion] ? tr("ATTIVO", "ON") : tr("SPENTO", "OFF"), 875, 465, 110,
                 patch[voiceMotion] ? u::mint : u::soft, 14, juce::Justification::centredRight);
        g.setColour(u::line);
        g.drawVerticalLine(332, 470, 609);
        for (int i = sceneRate; i < count; ++i)
        {
            auto& c = *widgets[size_t(i)];
            if (! c.isVisible()) continue;
            const bool drive = i >= levelDrive && i <= pulseDrive;
            const int x = drive ? c.getX() - 136 : c.getX() - 95;
            u::label(g, c.getTitle(), x, c.getY() + 4, drive ? 136 : 95, u::text, 14);
        }
        if (selected == 0 && ! drawing.isVisible())
            u::label(g, tr("La voce diretta resta senza ritardo.", "Direct voice stays at zero latency."),
                     670, 391, 318, u::soft);
        juce::Graphics::ScopedSaveState save(g);
        g.reduceClipRegion(0, 60, 640, 378);
        paintStage(g);
    }

    void resized() override
    {
        using namespace parallax;
        widgets[sceneOn]->setBounds(110, 9, 122, 35);
        widgets[objectEngine]->setBounds(240, 9, 188, 35);
        widgets[voiceMotion]->setBounds(436, 9, 190, 35);
        widgets[smartGuard]->setBounds(634, 9, 192, 35);
        widgets[scenePath]->setBounds(20, 504, 290, 31);
        widgets[sceneRate]->setBounds(115, 565, 195, 30);
        for (int i = 0; i < 4; ++i)
            widgets[size_t(levelDrive + i)]->setBounds(491 + 323 * (i % 2), 506 + 57 * (i / 2), 166, 30);
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < (i == 0 ? 3 : 7); ++j)
                widgets[size_t(base(i) + j)]->setBounds(765, 124 + 43 * j, 226, 30);
        for (int k = 0; k < 3; ++k)
            widgets[size_t(sceneSize + k)]->setBounds(765, 253 + 43 * k, 226, 30);
        drawing.setBounds(670, 375, 320, 55);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (dragging || ! juce::Rectangle<float>(0, 92, 640, 314).contains(e.position)) return;
        for (int i = 0; i < 4; ++i)
            if (show(i) && projected(i).getDistanceFrom(e.position) < 16) { select(i); break; }
        dragging = true;
        heightDrag = e.mods.isShiftDown();
        startEl = patch[size_t(base(selected) + 1)];
        edits.begin();
        for (int j = 0; j < 3; ++j) parameter(j)->beginChangeGesture();
        mouseDrag(e);
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (! dragging) return;
        const auto set = [&](int j, float v)
        {
            auto* p = parameter(j);
            p->setValueNotifyingHost(p->convertTo0to1(p->getNormalisableRange().snapToLegalValue(v)));
        };
        if (heightDrag) set(1, std::clamp(startEl - e.getDistanceFromDragStartY() * 0.8f, -90.0f, 90.0f));
        else
        {
            const float dx = (320 - e.position.x) / 260;
            const float dy = (250 - e.position.y - startEl * 0.52f) / 100;
            const float radius = std::sqrt(dx * dx + dy * dy);
            if (radius > 0.015f) set(0, std::atan2(dx, dy) * 57.29578f);
            set(2, std::clamp(radius * radius * 6, 0.3f, 6.0f));
        }
    }

    void mouseUp(const juce::MouseEvent&) override { finish(); }

private:
    static int base(int i) { return i == 0 ? int(parallax::mainAz) : int(parallax::objAAz) + (i - 1) * 7; }
    juce::RangedAudioParameter* parameter(int j)
    {
        return state.getParameter(parallax::definitions[size_t(base(selected) + j)].id);
    }

    void finish()
    {
        if (! dragging) return;
        for (int j = 0; j < 3; ++j) parameter(j)->endChangeGesture();
        edits.end();
        dragging = false;
    }

    void select(int i)
    {
        using namespace parallax;
        if (i != selected) finish();
        selected = i;
        for (int n = 0; n < 4; ++n)
        {
            tabs[size_t(n)].setToggleState(i == n, juce::dontSendNotification);
            for (int j = 0; j < (n ? 7 : 3); ++j)
                widgets[size_t(base(n) + j)]->setVisible(i == n);
        }
        for (auto k : { sceneSize, sceneFocus, doppler }) widgets[k]->setVisible(i == 0);
        drawing.setVisible(i == 0 && patch[scenePath] == 5);
        repaint();
    }

    bool show(int i) const { return i == 0 || patch[parallax::objectEngine] || i == selected; }

    static juce::Colour colour(int i)
    {
        namespace u = parallax::ui;
        return i == 0 ? u::mint : i == 1 ? u::lilac : i == 2 ? u::copper : juce::Colour(0xff81c5ff);
    }

    Point projected(int i) const
    {
        const auto k = size_t(base(i));
        const float angle = patch[k] * 0.017453293f;
        const float r = std::sqrt(patch[k+2] / 6);
        return {320 - 260 * r * std::sin(angle), 250 - 100 * r * std::cos(angle) - patch[k+1] * 0.52f};
    }

    void paintStage(juce::Graphics& g)
    {
        using namespace parallax;
        namespace u = parallax::ui;
        const auto centred = juce::Justification::centred;
        const bool on = patch[sceneOn] || patch[voiceMotion];
        const auto note = patch[fixedPan] ? tr("Disattiva Posizione fissa per ascoltare la scena.", "Disable Fixed Position to hear the stage.")
                        : patch[monoCheck] ? tr("Prova mono attiva", "Mono Check is on")
                        : patch[mix] == 0 || patch[width] == 0 ? tr("Alza Mix e Larghezza.", "Raise Mix and Width.")
                        : ! on && ! patch[objectEngine] ? tr("Anteprima   /   Attiva la scena o le voci", "Preview   /   Enable the scene or objects")
                        : tr("ASCOLTO IN CUFFIA", "HEADPHONE MONITORING");
        u::label(g, note, 18, 74, 605, u::mint, 15);
        g.setColour(u::line);
        for (float r : { 0.25f, 0.5f, 0.75f, 1.0f })
            g.drawEllipse(320 - 260 * r, 250 - 100 * r, 520 * r, 200 * r, 1.1f);
        for (int i = 0; i < 8; ++i)
        {
            const float a = i * 0.78539816f;
            g.drawLine(320, 250, 320 - 260 * std::sin(a), 250 - 100 * std::cos(a), 1);
        }
        u::label(g, tr("DAVANTI", "FRONT"), 250, 106, 140, u::soft, 13, centred);
        u::label(g, tr("DIETRO", "REAR"), 250, 370, 140, u::soft, 13, centred);
        u::label(g, "L", 12, 239, 34, u::soft, 16, centred);
        u::label(g, "R", 594, 239, 34, u::soft, 16, centred);
        g.setColour(u::soft);
        juce::Path head;
        head.addCentredArc(320, 250, 14, 14, 0, -1.8f, 1.8f, true);
        g.strokePath(head, juce::PathStrokeType(2));
        for (int x : { 305, 330 }) g.fillRoundedRectangle(float(x), 248, 5, 11, 2);
        if (patch[scenePath] != 0)
        {
            SceneControls settings;
            settings.path = int(patch[scenePath]);
            settings.main = { patch[mainAz], patch[mainEl], patch[mainDist] };
            std::array<float, 8> curve;
            for (size_t j = 0; j < curve.size(); ++j) curve[j] = patch[curve0 + j] * 0.01f;
            juce::Path path;
            for (int j = 0; j <= 128; ++j)
            {
                const auto point = scenePosition(settings, j / 128.0f, {}, curve);
                const float a = point.az * 0.017453293f;
                const float r = std::sqrt(point.distance / 6);
                const Point xy {320 - 260 * r * std::sin(a), 250 - 100 * r * std::cos(a) - point.el * 0.52f};
                if (j == 0) path.startNewSubPath(xy);
                else path.lineTo(xy);
            }
            g.setColour(u::mint.withAlpha(0.55f));
            g.strokePath(path, juce::PathStrokeType(1.6f));
        }
        // Le lettere indicano le ancore. Gli anelli seguono i vettori del motore.
        for (int n = 0; n < 4; ++n)
        {
            const int i = (selected + n + 1) % 4;
            if (! show(i)) continue;
            const auto k = size_t(base(i));
            const auto p = projected(i);
            const auto col = colour(i);
            const auto floor = p.translated(0, patch[k+1] * 0.52f);
            g.setColour(col.withAlpha(0.48f));
            g.drawLine(320, 250, floor.x, floor.y, 1.25f);
            g.drawLine({floor, p}, 1.75f);
            g.fillEllipse(floor.x - 3, floor.y - 3, 6, 6);
            const float r = i == selected ? 13 : 10;
            g.setColour(col.withAlpha(0.12f));
            g.fillEllipse(p.x - 21, p.y - 21, 42, 42);
            g.setColour(col);
            g.fillEllipse(p.x - r, p.y - r, 2 * r, 2 * r);
            u::label(g, i == 0 ? "V" : tabs[size_t(i)].getButtonText(), int(p.x) - 13, int(p.y) - 11, 26, u::ink, 15, centred);
            if (patch[fixedPan] || ! (i ? bool(patch[objectEngine]) : on)) continue;
            const auto read = [&](int j) { return meters.scenePosition[size_t(3 * i + j)].load(std::memory_order_relaxed); };
            const float x = read(0), y = read(1), z = read(2);
            if (x*x + y*y + z*z < 0.3f) continue;
            const float r0 = std::sqrt(meters.sceneDistance[size_t(i)].load(std::memory_order_relaxed) / 6);
            const float az = std::atan2(y, x);
            const Point live {320 - 260 * r0 * std::sin(az),
                              250 - 100 * r0 * std::cos(az) - 29.79f * std::asin(std::clamp(z, -1.0f, 1.0f))};
            g.setColour(col);
            g.drawEllipse(live.x - 17, live.y - 17, 34, 34, 1.8f);
        }
        u::label(g, tr("Trascina per spostare   ·   Maiusc + trascina per l'altezza", "Drag to position   ·   Shift + drag for elevation"),
                 12, 402, 616, u::soft, 14, centred);
    }

    parallax::State& state;
    parallax::MeterFeed& meters;
    parallax::EditSession& edits;
    ParallaxDrawPad drawing;
    parallax::ui::Strings tr;
    std::array<juce::Component*, parallax::count> widgets {};
    std::array<juce::TextButton, 4> tabs;
    juce::TextButton close;
    Patch patch {};
    int selected = 0;
    float startEl = 0;
    bool dragging = false, heightDrag = false;
};
