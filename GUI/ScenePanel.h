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
        close.setBounds(938, 9, 70, 35);
        close.onClick = [this] { finish(); setVisible(false); };
        init(multiView, "multiView");
        multiView.setBounds(812, 9, 118, 35);
        multiView.onClick = [this] { multiPage = ! multiPage; select(multiPage ? 1 : 0); };
        for (int i = 0; i <= parallax::maxCopies; ++i)
        {
            auto& tab = tabs[size_t(i)];
            init(tab, "source" + juce::String(i));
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
        multiView.setTitle("Multi-Voice Spatial Engine");
        multiView.setTooltip(tr("Apri o chiudi i controlli delle otto copie. Scegli Spento per tornare alla scena originale.",
                                "Show or hide controls for eight copies. Choose Off to restore the original scene."));
        drawing.setLanguage(tr);
        for (int i = 0; i <= maxCopies; ++i)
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
        static constexpr const char* rotationNames[] = { "Rotazione", "Accelerazione", "Verso", "Giri", "Ripeti giro" };
        for (int i = sceneOn; i < count; ++i)
        {
            const auto idx = size_t(i);
            auto& c = *widgets[idx];
            const int field = i < objAAz ? i - mainAz : (i - (i < objDAz ? objAAz : objDAz)) % 7;
            const auto name = i == multiMode ? tr("Modalità", "Mode")
                            : i == multiCount ? tr("Copie", "Copies")
                            : i == multiSync ? tr("Velocità comune", "Shared speed")
                            : i == multiAuto ? tr("Distribuisci a 360°", "Distribute 360°")
                            : isCopyPath(i) ? tr("Percorso", "Path")
                            : i >= objATilt ? tr("Inclinazione", "Tilt")
                            : i >= rotationMode && i < multiMode ? tr(rotationNames[i - rotationMode], definitions[idx].name)
                            : i == sceneOn ? tr("Voce 3D", "3D Voice")
                            : i < mainAz ? tr(names[i - sceneOn], definitions[idx].name) : tr(it[field], en[field]);
            c.setTitle(name);
            auto tip = name;
            if (i == sceneOn) tip = tr("Posiziona la voce principale in cuffia.", "Place the main voice over headphones.");
            if (i == objectEngine) tip = tr("Aggiungi le copie A, B e C.", "Add copies A, B and C.");
            if (i == multiMode) tip = tr("Scegli una modalità per attivare le copie. Spento ripristina la scena precedente.",
                                         "Choose a mode to activate copies. Off restores the previous scene.");
            if (i == multiSync) tip = tr("Disattiva per usare Orbita di ogni voce. A zero la copia è ferma.",
                                         "Turn off to use each voice's Orbit. Zero keeps a copy still.");
            if (i == multiAuto) tip = tr("Disattiva per scegliere l'azimut iniziale delle copie.",
                                         "Turn off to set each copy's initial azimuth.");
            if (i == voiceMotion) tip = tr("Muovi la voce in base al parlato, anche con Scena 3D spenta.",
                                          "Move the voice in response to speech even if 3D Scene is off.");
            if (i == smartGuard) tip = tr("Controlla il Side in tre bande, anche in Stereo.",
                                         "Control generated Side in three bands, including Stereo.");
            if (i == rotationMode) tip = tr("Originale usa la traiettoria salvata. Gli altri modi ruotano la voce principale.",
                                            "Original uses the saved trajectory. Other modes rotate the lead voice.");
            if (i == rotationDirection) tip = tr("Sul percorso breve decide il verso solo a 180°.",
                                                 "Shortest Path uses this direction only for a 180° tie.");
            if (i == rotationAccel) tip = tr("Variazione di velocità in giri al secondo per secondo.",
                                             "Change in speed in revolutions per second squared.");
            if (i == rotationRestart) tip = tr("Ogni clic riavvia il giro dalla posizione corrente.",
                                               "Each click restarts the turn from the current position.");
            if (i >= levelDrive && i <= pulseDrive)
                tip += tr(". Zero disattiva il collegamento. Valori negativi lo invertono.",
                          ". Set zero to disable the link or use negative values to reverse it.");
            if (auto* b = dynamic_cast<juce::TextButton*>(&c)) b->setButtonText(name);
            if (auto* client = dynamic_cast<juce::SettableTooltipClient*>(&c)) client->setTooltip(tip);
        }
        const auto translate = [&](Key k, const juce::StringArray& italian)
        {
            auto& menu = static_cast<juce::ComboBox&>(*widgets[k]);
            const int chosen = menu.getSelectedId();
            const auto paths = tr.language == ui::Language::italian ? italian
                : state.getParameter(definitions[k].id)->getAllValueStrings();
            for (int i = 0; i < paths.size(); ++i) menu.changeItemText(i + 1, paths[i]);
            menu.setSelectedId(chosen, juce::dontSendNotification);
        };
        translate(scenePath, { "Fissa", "Orbita", "Otto", "Spirale", "Deriva", "Disegno" });
        translate(rotationMode, { "Originale", "Percorso breve", "Giro completo", "Giri multipli",
                                   "Orbita infinita", "Boomerang", "Vortice" });
        translate(rotationDirection, { "Antiorario", "Orario" });
        translate(multiMode, { "Spento", "Double Orbit", "Quad Orbit", "Cross Orbit", "Swarm",
                               "Black Hole", "Voice Tornado", "Mirror Motion", "Chaos" });
        for (int i = 0; i < maxCopies; ++i)
            translate(Key(copyTilt(i) + 1), { "Da modalità", "Orbita", "Otto", "Spirale", "Disegno" });
        select(selected);
    }

    void update(const Patch& next)
    {
        using namespace parallax;
        const bool changed = patch != next;
        patch = next;
        if (changed) select(selected);
        if (changed || next[sceneOn] || next[voiceMotion] || next[objectEngine] || next[multiMode])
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
        if (multiPage)
        {
            paintControls(g);
            paintStage(g);
            return;
        }
        const auto mode = Rotation(int(patch[rotationMode]));
        u::label(g, tr("ROTAZIONE", "ROTATION"), 20, 458, 208, u::mint, 15);
        u::label(g, mode == Rotation::original ? tr("TRAIETTORIA", "TRAJECTORY") : tr("VERSO", "DIRECTION"),
                 252, 458, 216, u::mint, 15);
        u::label(g, tr("MOVIMENTO CONTROLLATO DALLA VOCE", "VOICE-CONTROLLED MOVEMENT"),
                 500, 458, 395, u::lilac, 15);
        u::label(g, patch[voiceMotion] ? tr("ATTIVO", "ON") : tr("SPENTO", "OFF"), 900, 458, 85,
                 patch[voiceMotion] ? u::mint : u::soft, 14, juce::Justification::centredRight);
        g.setColour(u::line);
        g.drawVerticalLine(483, 466, 613);
        for (int i = sceneRate; i < rotationMode; ++i)
        {
            auto& c = *widgets[size_t(i)];
            if (! c.isVisible()) continue;
            const bool drive = i >= levelDrive && i <= pulseDrive;
            if (drive) u::label(g, c.getTitle(), c.getX(), c.getY() - 22, c.getWidth());
            else if (i != sceneRate) u::label(g, c.getTitle(), c.getX() - 95, c.getY() + 4, 95);
        }
        u::label(g, tr("Velocità", "Speed"), 20, 527, 63);
        if (mode != Rotation::original) u::label(g, "Accel.", 252, 527, 47);
        if (mode == Rotation::multi) u::label(g, tr("Giri", "Turns"), 20, 571, 60);
        else if (mode == Rotation::shortest)
            u::label(g, tr("A 180° il verso decide tra i due archi uguali.", "At 180° direction breaks the tie."), 20, 571, 450, u::soft);
        else if (mode != Rotation::full && ! patch[sceneOn] && ! patch[voiceMotion])
            u::label(g, tr("Attiva Voce 3D o Movimento vocale.", "Enable 3D Voice or Voice Motion."), 20, 571, 450, u::soft);
        else if (mode == Rotation::infinite || mode == Rotation::vortex || mode == Rotation::boomerang)
            u::label(g, tr("Durata di un giro a regime", "Time per turn at steady speed") + "    "
                       + juce::String(1.0 / std::max(0.01f, patch[sceneRate]), 2) + " s", 20, 571, 450, u::soft);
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
        widgets[sceneOn]->setBounds(106, 9, 105, 35);
        widgets[objectEngine]->setBounds(219, 9, 187, 35);
        widgets[voiceMotion]->setBounds(414, 9, 186, 35);
        widgets[smartGuard]->setBounds(608, 9, 196, 35);
        widgets[rotationMode]->setBounds(20, 483, 214, 30);
        for (auto k : { scenePath, rotationDirection }) widgets[k]->setBounds(252, 483, 214, 30);
        widgets[sceneRate]->setBounds(83, 523, 151, 30);
        widgets[rotationAccel]->setBounds(299, 523, 167, 30);
        widgets[rotationTurns]->setBounds(83, 567, 151, 30);
        widgets[rotationRestart]->setBounds(252, 567, 214, 30);
        for (int i = 0; i < 4; ++i)
            widgets[size_t(levelDrive + i)]->setBounds(500 + 253 * (i % 2), 508 + 68 * (i / 2), 235, 30);
        for (int i = 0; i <= maxCopies; ++i)
            for (int j = 0; j < (i == 0 ? 3 : 7); ++j)
                widgets[size_t(base(i) + j)]->setBounds(765, 124 + 43 * j, 226, 30);
        for (int k = 0; k < 3; ++k)
            widgets[size_t(sceneSize + k)]->setBounds(765, 253 + 43 * k, 226, 30);
        drawing.setBounds(670, 375, 320, 55);
        if (! multiPage) return;
        widgets[multiMode]->setBounds(20, 490, 260, 32);
        widgets[multiCount]->setBounds(87, 533, 193, 30);
        widgets[multiSync]->setBounds(318, 466, 155, 32);
        widgets[multiAuto]->setBounds(483, 466, 158, 32);
        widgets[rotationDirection]->setBounds(318, 512, 132, 30);
        widgets[sceneRate]->setBounds(456, 512, 185, 30);
        widgets[rotationAccel]->setBounds(437, 557, 204, 30);
        for (int i = 0; i < maxCopies; ++i)
        {
            widgets[size_t(copyTilt(i))]->setBounds(773, 545, 217, 30);
            widgets[size_t(copyTilt(i)+1)]->setBounds(773, 500, 217, 30);
        }
        drawing.setBounds(674, 578, 314, 46);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (dragging || ! juce::Rectangle<float>(0, 92, 640, 314).contains(e.position)) return;
        if (multiPage)
        {
            for (int i = 1; i <= activeCopies(); ++i)
                if (locations[size_t(i)].getDistanceFrom(e.position) < 17) { select(i); break; }
            return;
        }
        for (int i = 0; i < 4; ++i)
            if (! patch[parallax::multiMode] && show(i) && projected(i).getDistanceFrom(e.position) < 16) { select(i); break; }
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
    static int base(int i) { return i == 0 ? int(parallax::mainAz) : parallax::copyBase(i - 1); }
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

    int activeCopies() const
    {
        parallax::SceneControls s;
        s.multi = parallax::Ensemble(int(patch[parallax::multiMode]));
        s.voices = int(patch[parallax::multiCount]);
        return s.multi == parallax::Ensemble::off ? parallax::maxCopies : s.copyCount();
    }

    void select(int i)
    {
        using namespace parallax;
        const auto group = Ensemble(int(patch[multiMode]));
        const bool active = group != Ensemble::off;
        const bool pair = group == Ensemble::mirror;
        const int voices = activeCopies();
        i = multiPage ? std::clamp(i, 1, voices) : active ? 0 : std::min(i, 3);
        if (i != selected) finish();
        selected = i;
        multiView.setButtonText(multiPage ? tr("‹ Scena", "‹ Stage") : active ? "Multi-Voice •" : "Multi-Voice");
        multiView.setToggleState(multiPage, juce::dontSendNotification);
        widgets[objectEngine]->setEnabled(! active);
        const bool follow = pair && i == 2;
        for (int n = 0; n <= maxCopies; ++n)
        {
            auto& tab = tabs[size_t(n)];
            tab.setVisible(multiPage ? n > 0 : n == 0 || (! active && n <= 3));
            tab.setEnabled(! multiPage || n <= voices);
            tab.setBounds(multiPage ? 669 + 41 * (n - 1) : 669 + 82 * n, 77, multiPage ? 36 : 75, 32);
            tab.setToggleState(i == n, juce::dontSendNotification);
            for (int j = 0; j < (n ? 7 : 3); ++j)
            {
                auto& w = *widgets[size_t(base(n) + j)];
                w.setVisible(i == n);
                w.setEnabled(! multiPage || (j == 0 ? ! follow && ! patch[multiAuto]
                             : j == 6 ? ! follow && ! patch[multiSync] : j != 1 || ! follow));
            }
            if (n > 0)
                for (int j = 0; j < 2; ++j)
                {
                    auto& w = *widgets[size_t(copyTilt(n - 1) + j)];
                    w.setVisible(multiPage && i == n);
                    w.setEnabled(! follow);
                }
        }
        for (int k = levelDrive; k <= pulseDrive; ++k) widgets[size_t(k)]->setVisible(! multiPage);
        for (auto k : { multiMode, multiSync, multiAuto }) widgets[k]->setVisible(multiPage);
        const bool variable = group == Ensemble::swarm || group == Ensemble::blackHole
                           || group == Ensemble::tornado || group == Ensemble::chaos;
        widgets[multiCount]->setVisible(multiPage && variable);
        widgets[sceneRate]->setEnabled(! multiPage || patch[multiSync]);
        widgets[rotationDirection]->setEnabled(! multiPage || patch[multiSync]);
        for (auto k : { sceneSize, sceneFocus, doppler }) widgets[k]->setVisible(i == 0);
        const auto mode = Rotation(int(patch[rotationMode]));
        widgets[rotationMode]->setVisible(! multiPage);
        widgets[scenePath]->setVisible(! multiPage && mode == Rotation::original);
        widgets[rotationDirection]->setVisible(multiPage || mode != Rotation::original);
        widgets[rotationAccel]->setVisible(multiPage || mode != Rotation::original);
        widgets[rotationTurns]->setVisible(! multiPage && mode == Rotation::multi);
        widgets[rotationRestart]->setVisible(! multiPage && (mode == Rotation::multi || mode == Rotation::full));
        drawing.setVisible(multiPage ? ! follow && patch[size_t(copyTilt(i-1)+1)] == int(CopyPath::draw)
                                     : i == 0 && mode == Rotation::original && patch[scenePath] == 5);
        resized();
        repaint();
    }

    void paintControls(juce::Graphics& g)
    {
        using namespace parallax;
        namespace u = parallax::ui;
        for (int j = 0; j < 7; ++j)
        {
            const auto& w = *widgets[size_t(base(selected) + j)];
            u::label(g, w.getTitle(), 670, w.getY() + 4, 95, w.isEnabled() ? u::text : u::soft);
        }
        g.setColour(u::line);
        for (int x : { 299, 657 }) g.drawVerticalLine(x, 466, 613);
        u::label(g, "MULTI-VOICE SPATIAL ENGINE", 20, 461, 265, u::mint, 15);
        const auto group = Ensemble(int(patch[multiMode]));
        if (widgets[multiCount]->isVisible()) u::label(g, tr("Copie", "Copies"), 20, 537, 65);
        else if (group == Ensemble::off)
            u::label(g, tr("Scegli una modalità per iniziare.", "Choose a mode to begin."), 20, 537, 264);
        else u::label(g, juce::String(activeCopies()) + tr(" copie", " copies"), 20, 537, 255);
        u::label(g, patch[sceneOn] || patch[voiceMotion] ? tr("Voce principale in 3D", "3D lead voice")
                 : tr("Voce principale al centro", "Lead voice in the centre"), 20, 584, 265, u::soft);
        u::label(g, tr("Accelerazione", "Acceleration"), 318, 561, 120);
        u::label(g, patch[multiSync] ? tr("Velocità e verso condivisi con Voce 3D.", "Speed and direction shared with 3D Voice.")
                                    : tr("Orbita per copia. A 0 Hz resta ferma.", "Orbit per copy. At 0 Hz it stays still."),
                 318, 594, 325, u::soft, 14);
        u::label(g, tr("COPIA ", "COPY ") + tabs[size_t(selected)].getButtonText(), 675, 467, 310, colour(selected), 16);
        u::label(g, tr("Percorso", "Path"), 675, 504, 98);
        u::label(g, tr("Inclinazione", "Tilt"), 675, 549, 98);
        if (! drawing.isVisible())
            u::label(g, group == Ensemble::mirror && selected == 2 ? tr("B rispecchia il percorso di A.", "B mirrors the path of A.")
                        : patch[multiAuto] ? tr("Azimut automatico a 360°", "Automatic 360° azimuth")
                                           : tr("Azimut iniziale manuale", "Manual initial azimuth"), 675, 594, 315, u::soft, 14);
    }

    bool show(int i) const { return i == 0 || patch[parallax::objectEngine] || i == selected; }

    static juce::Colour colour(int i)
    {
        namespace u = parallax::ui;
        const juce::Colour colours[] { u::mint, u::lilac, u::copper, juce::Colour(0xff81c5ff),
            juce::Colour(0xfff6dc7d), juce::Colour(0xfff695be), juce::Colour(0xffb3de83),
            juce::Colour(0xff97a4ff), juce::Colour(0xff6eddec) };
        return colours[i];
    }

    Point projected(int i) const
    {
        const auto k = size_t(base(i));
        const float angle = patch[k] * 0.017453293f;
        const float r = std::sqrt(patch[k+2] / 6);
        return {320 - 260 * r * std::sin(angle), 250 - 100 * r * std::cos(angle) - patch[k+1] * 0.52f};
    }

    void paintCopies(juce::Graphics& g)
    {
        using namespace parallax;
        using namespace parallax::ui;
        Controls preview;
        auto& s = preview.scene;
        s.multi = patch[multiMode] ? Ensemble(int(patch[multiMode])) : Ensemble::quad;
        s.distribute = patch[multiAuto] != 0;
        s.voices = int(patch[multiCount]);
        for (int i = 0; i < maxCopies; ++i)
        {
            const auto k = size_t(copyBase(i)), t = size_t(copyTilt(i));
            auto& v = s.copies[size_t(i)];
            v = { patch[k], patch[k+1], patch[k+2] };
            v.tilt = patch[t];
            v.path = CopyPath(int(patch[t+1]));
            preview.curve[size_t(i)] = 0.01f * patch[curve0+i];
        }
        const int n = s.copyCount();
        locations.fill({ -100, -100 });
        for (int i = 0; i <= n; ++i)
        {
            if (i == 0 && ! patch[sceneOn] && ! patch[voiceMotion]) continue;
            const auto idx = size_t(i);
            const auto read = [&](size_t k) { return meters.scenePosition[3 * idx + k].load(std::memory_order_relaxed); };
            Direction d { read(0), read(1), read(2) };
            float distance = meters.sceneDistance[idx].load(std::memory_order_relaxed);
            if (d.x*d.x + d.y*d.y + d.z*d.z < 0.01f || patch[fixedPan] || (! patch[multiMode] && i != 0))
            {
                if (! i) continue;
                const auto p = MultiVoice{}.position(preview, i - 1);
                d = p.direction;
                distance = p.distance;
            }
            const float radius = std::sqrt(distance / 6);
            const Point floor { 320 - 260 * radius * d.y, 250 - 100 * radius * d.x };
            const auto anchor = floor.translated(0, -70 * d.z);
            // Conserva il punto della sorgente, spostando solo la lettera
            // se due proiezioni coincidono o coprono l'ascoltatore.
            const auto clear = [&](Point candidate)
            {
                if (candidate.y < 115 || candidate.y > 386 || candidate.getDistanceFrom({320, 250}) < 33)
                    return false;
                for (int k = 0; k < i; ++k)
                    if (candidate.getDistanceFrom(locations[size_t(k)]) < 31) return false;
                return true;
            };
            Point p = anchor;
            for (int step = 0; step < 48 && ! clear(p); ++step)
            {
                const float r = 12.0f * (1 + step / 8);
                const float a = 0.78539816f * (step % 8);
                p = anchor.translated(r * std::cos(a), r * std::sin(a));
            }
            locations[idx] = p;
            const auto col = colour(i);
            const float r = i == selected ? 14 : 11;
            g.setColour(col.withAlpha(0.35f));
            g.drawLine(320, 250, floor.x, floor.y, 1);
            g.drawLine({floor, anchor}, 1.6f);
            g.fillEllipse(floor.x-3, floor.y-3, 6, 6);
            if (anchor != p)
            {
                g.setColour(col.withAlpha(0.8f));
                g.drawLine({anchor, p}, 1.0f);
                g.fillEllipse(anchor.x-2, anchor.y-2, 4, 4);
            }
            g.setColour(col.withAlpha(0.12f));
            g.fillEllipse(p.x-21, p.y-21, 42, 42);
            g.setColour(col);
            if (i == selected) g.drawEllipse(p.x-18, p.y-18, 36, 36, 1.5f);
            g.fillEllipse(p.x-r, p.y-r, 2*r, 2*r);
            label(g, i == 0 ? "V" : tabs[idx].getButtonText(), int(p.x)-13, int(p.y)-11, 26, ink, 15, juce::Justification::centred);
        }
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
                        : patch[multiMode] ? juce::String("MULTI-VOICE   /   ") + static_cast<juce::ComboBox&>(*widgets[multiMode]).getText()
                        : multiPage ? tr("Anteprima   /   Quad Orbit", "Preview   /   Quad Orbit")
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
        if (multiPage || patch[multiMode])
        {
            paintCopies(g);
            u::label(g, multiPage ? tr("Seleziona una copia nella scena o con le lettere A–H.", "Select a copy on the stage or with the A–H tabs.")
                                  : tr("Trascina per spostare la voce principale.", "Drag to position the lead voice."),
                     12, 402, 616, u::soft, 14, centred);
            return;
        }
        const auto mode = Rotation(int(patch[rotationMode]));
        if (mode == Rotation::original ? patch[scenePath] != 0 : mode != Rotation::shortest)
        {
            SceneControls settings;
            settings.path = mode == Rotation::original ? int(patch[scenePath]) : 1;
            settings.main = { patch[mainAz], patch[mainEl], patch[mainDist] };
            std::array<float, 8> curve;
            for (size_t j = 0; j < curve.size(); ++j) curve[j] = patch[curve0 + j] * 0.01f;
            juce::Path path;
            for (int j = 0; j <= 128; ++j)
            {
                auto point = scenePosition(settings, j / 128.0f, {}, curve);
                if (mode == Rotation::vortex)
                    point.distance = SceneRotation::vortexDistance(settings.main.distance, j / 128.0f);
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
    std::array<juce::TextButton, 1 + parallax::maxCopies> tabs;
    std::array<Point, 1 + parallax::maxCopies> locations {};
    juce::TextButton close, multiView;
    Patch patch {};
    int selected = 0;
    float startEl = 0;
    bool dragging = false, heightDrag = false, multiPage = false;
};
