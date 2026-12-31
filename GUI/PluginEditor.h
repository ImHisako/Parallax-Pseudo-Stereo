#pragma once

#include "DrawPad.h"
#include "LanguageSelector.h"
#include "Meters.h"
#include "PresetBox.h"

class ParallaxProcessor;
class ParallaxScenePanel;
class ParallaxCalibrationPanel;

class ParallaxEditor final : public juce::AudioProcessorEditor, private juce::Timer,
                             private parallax::ui::LanguagePreference::Listener
{
public:
    explicit ParallaxEditor(ParallaxProcessor&, parallax::ui::LanguagePreference& =
                                               parallax::ui::LanguagePreference::shared());
    void enableVoicemeeter();
    ~ParallaxEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;

private:
    void timerCallback() override;
    void languageChanged(parallax::ui::Language) override;
    void showStatus(const juce::String& italian, const juce::String& english);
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
    void paintPosition(juce::Graphics&);
    int rowY(parallax::Key, int) const noexcept;
    using State = parallax::State;
    struct EditorLogo;
    juce::SharedResourcePointer<EditorLogo> logo;
    ParallaxProcessor& plugin;
    parallax::ui::LanguagePreference& preference;
    parallax::ui::Strings tr;
    parallax::ui::LanguageSelector language;
    parallax::EditSession edits;
    ParallaxDrawPad pad;
    ParallaxMeters meters;
    ParallaxPresetBox presets;
    juce::TextButton voicemeeter { "Voicemeeter" };
    juce::TextButton open, save, a { "A" }, b { "B" }, copy { "A > B" }, undo, redo, learn;
    juce::Label status, syncStatus;
    juce::String statusIt { "Riferimento in dB Side/Mid" }, statusEn { "Side/Mid reference in dB" };
    juce::TextButton livePanel, midiInput, osc, sync;
    juce::TextButton sceneButton;
    std::unique_ptr<ParallaxScenePanel> scenePanel;
    juce::TextButton calibrate;
    std::unique_ptr<ParallaxCalibrationPanel> calibration;
    std::array<juce::TextButton, 3> positions;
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
    bool spatial = false, encode = false, decode = false, fixed = false;
};
