#pragma once

#include "DrawPad.h"
#include "Meters.h"
#include "PresetBox.h"

class ParallaxProcessor;

class ParallaxEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ParallaxEditor(ParallaxProcessor&);
    void enableVoicemeeter();
    ~ParallaxEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;

private:
    void timerCallback() override;
    void refresh();
    void showVoicemeeterMenu();
    void chooseFile(bool save);
    void learnReference();
    void showLivePanel(bool);
    void chooseMidi();
    void chooseSyncFolder();
    void updateConnections();
    void addParameter(parallax::Key);
    void paintSpace(juce::Graphics&);
    int rowY(parallax::Key, int) const noexcept;
    using State = parallax::State;
    ParallaxProcessor& plugin;
    parallax::EditSession edits;
    ParallaxDrawPad pad;
    ParallaxMeters meters;
    ParallaxPresetBox presets;
    juce::TextButton voicemeeter { "Voicemeeter" };
    juce::TextButton open { "Apri" }, save { "Salva" }, a { "A" }, b { "B" }, copy { "A > B" },
                     undo { "Annulla" }, redo { "Ripeti" }, learn { "Acquisisci riferimento" };
    juce::Label status, syncStatus;
    juce::TextButton livePanel { "Live / I/O" }, midiInput { "Scegli MIDI" }, osc { "Avvia OSC" },
                     sync { "Cloud..." };
    juce::TextEditor oscPort;
    std::array<juce::TextButton, 4> sceneButtons, storeButtons;
    int bedChannels = 0;
    std::array<std::unique_ptr<juce::Component>, parallax::count> controls;
    std::array<std::unique_ptr<State::SliderAttachment>, parallax::count> sliders;
    std::array<std::unique_ptr<State::ComboBoxAttachment>, parallax::count> choices;
    std::array<std::unique_ptr<State::ButtonAttachment>, parallax::count> buttons;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::TooltipWindow tips { this, 550 };
    juce::AffineTransform scale;
    int focusOrder = 0;
    int mode = -1;
    int displayedProgram = -1;
    parallax::Patch lastPatch {};
    float lastTurns = -1;
    bool spatial = false, encode = false, decode = false;
};
