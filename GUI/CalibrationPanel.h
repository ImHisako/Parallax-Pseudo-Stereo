#pragma once
#include "EditSession.h"
#include "Language.h"
#include "Theme.h"
#include "DSP/VoiceCalibration.h"

class ParallaxCalibrationPanel final : public juce::Component
{
    using Status = parallax::VoiceCalibration::Status;
public:
    ParallaxCalibrationPanel(parallax::VoiceCalibration& input, parallax::Bank& bank,
                             parallax::EditSession& history, void (*style)(juce::Button&))
        : analysis(input)
    {
        setComponentID("calibrationPanel");
        setOpaque(true);
        setFocusContainerType(FocusContainerType::keyboardFocusContainer);
        start.setComponentID("startCalibration");
        apply.setComponentID("applyCalibration");
        close.setComponentID("closeCalibration");
        int i = 0;
        for (auto* b : { &start, &apply, &close })
        {
            style(*b);
            b->setWantsKeyboardFocus(true);
            b->setHasFocusOutline(true);
            b->setBounds(807, 21 + 49 * i, 180, 39);
            b->setExplicitFocusOrder(++i);
            addAndMakeVisible(b);
        }
        apply.setColour(juce::TextButton::buttonColourId, parallax::ui::mint);
        apply.setColour(juce::TextButton::textColourOffId, parallax::ui::ink);
        start.onClick = [this] { analysis.start(); refresh(); };
        close.onClick = [this] { dismiss(); };
        apply.onClick = [this, &bank, &history]
        {
            if (analysis.status() != Status::ready) return;
            const auto v = analysis.suggestion();
            auto patch = bank.capture();
            patch[parallax::width] = float(v.width);
            patch[parallax::bassMono] = float(v.bass);
            patch[parallax::transientPreserve] = float(v.transient);
            patch[parallax::monoSafe] = 1;
            if (stage) patch[parallax::sceneRate] = suggestedRate(v);
            else patch[parallax::motion] = float(v.motion);
            history.apply(patch);
            dismiss();
        };
    }

    void dismiss()
    {
        analysis.cancel();
        setVisible(false);
    }

    void setLanguage(parallax::ui::Strings value)
    {
        tr = value;
        setTitle(tr("Calibrazione vocale", "Voice Calibration"));
        apply.setButtonText(tr("Applica suggerimenti", "Apply suggestions"));
        close.setButtonText(tr("Annulla", "Cancel"));
        refresh(true);
    }

    void updateRouting(const parallax::Patch& patch)
    {
        using namespace parallax;
        const bool voice = patch[sceneOn] || patch[voiceMotion] || (patch[multiMode] && patch[multiSync]);
        const bool held = patch[fixedPan] || (patch[fullAutoPan] && ! voice && ! patch[multiMode] && ! patch[objectEngine] && ! patch[spatialMode]);
        const bool changed = stage != voice || blocked != held;
        stage = voice;
        blocked = held;
        refresh(changed);
    }

    void refresh(bool force = false)
    {
        const auto status = analysis.status();
        const auto percent = status == Status::listening ? int(100 * analysis.progress()) : 0;
        if (! force && status == displayed && progress == percent) return;
        displayed = status;
        progress = percent;
        const bool busy = status == Status::listening || status == Status::requested;
        start.setButtonText(status == Status::idle ? tr("Avvia analisi", "Start analysis") : tr("Ripeti analisi", "Try again"));
        start.setEnabled(! busy);
        apply.setEnabled(status == Status::ready);
        for (auto* b : { &start, &apply, &close }) b->setTitle(b->getButtonText());
        message = tr("Parla per quattro secondi a volume normale. Tieni attivo l’ingresso audio.",
                     "Speak normally for four seconds. Keep audio input running.");
        if (status == Status::quiet)
            message = tr("Segnale insufficiente. Controlla l’ingresso e ripeti con una frase più lunga.",
                         "Not enough signal. Check the input and try a longer phrase.");
        else if (status == Status::overload)
            message = tr("Ingresso saturo o non valido. Riduci il guadagno del microfono e riprova.",
                         "Clipped or invalid input. Lower microphone gain and try again.");
        else if (status == Status::ready)
        {
            const auto v = analysis.suggestion();
            titles = { tr("Larghezza", "Width"), tr("Bassi mono", "Bass Mono"),
                       tr("Transienti", "Transient Preserve"), tr("Movimento", "Motion"), tr("Protezione mono", "Mono Safe") };
            values = { juce::String(v.width) + "%", juce::String(v.bass) + " Hz", juce::String(v.transient) + "%",
                       juce::String(v.motion) + "%", tr("Attiva", "On") };
            if (stage)
            {
                titles[3] = tr("Velocità 3D", "3D Speed");
                values[3] = juce::String(suggestedRate(v), 2) + " Hz";
            }
            message.clear();
            for (size_t i = 0; i < titles.size(); ++i)
                message += titles[i] + " " + values[i] + "  ";
        }
        setDescription(message);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        namespace u = parallax::ui;
        g.fillAll(u::ink);
        u::panel(g, 0, 0, 1008, 184);
        u::label(g, getTitle(), 24, 21, 560, u::mint, 20);
        if (displayed == Status::ready)
        {
            for (size_t i = 0; i < titles.size(); ++i)
            {
                const int x = 24 + int(i) * 153;
                u::label(g, titles[i], x, 53, 149, u::soft);
                u::label(g, values[i], x, 77, 149, u::text, 20);
            }
        }
        else
        {
            u::label(g, message, 24, 56, 754, u::text, 16);
            g.setColour(u::line);
            g.fillRoundedRectangle(24, 96, 684, 7, 3.5f);
            g.setColour(u::mint);
            if (progress > 0) g.fillRoundedRectangle(24, 96, 6.84f * progress, 7, 3.5f);
            u::label(g, juce::String(progress) + "%", 721, 88, 60, u::mint);
        }
        u::label(g, tr("Solo analisi locale. Nessuna registrazione. Il suono cambia dopo Applica.",
                       "Local analysis only. No recording. Sound changes only when you apply."), 24, 118, 760, u::soft);
        const auto hint = blocked ? tr("Per sentire i suggerimenti disattiva Posizione fissa e Pan automatico.",
                                       "Disable Fixed Position and Full Auto Pan to hear the suggestions.")
                        : stage ? tr("Velocità 3D regola la voce principale e le copie sincronizzate. I percorsi restano invariati.",
                                     "3D Speed controls the lead and synced copies. Paths stay unchanged.")
                        : tr("Movimento agisce in Stereo. La calibrazione conserva pan, Mix e guadagno.",
                             "Motion affects Stereo. Calibration keeps pan, Mix and gain unchanged.");
        u::label(g, hint, 24, 143, 760, blocked ? u::copper : u::soft);
    }
private:
    static float suggestedRate(parallax::VoiceCalibration::Suggestion v) noexcept
    {
        // Per la voce principale 0,09–0,32 Hz, più lenta sugli attacchi.
        return (8 + v.motion) * 0.01f;
    }
    bool stage = false, blocked = false;
    parallax::VoiceCalibration& analysis;
    parallax::ui::Strings tr;
    juce::TextButton start, apply, close;
    std::array<juce::String, 5> titles, values;
    Status displayed = Status::idle;
    int progress = 0;
    juce::String message;
};
