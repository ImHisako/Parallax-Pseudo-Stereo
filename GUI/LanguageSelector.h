#pragma once
#include "Language.h"
#include "Theme.h"

namespace parallax::ui
{
    // Il menu espone i nomi completi anche agli screen reader. Solo il
    // pulsante chiuso usa la sigla per lasciare spazio ai controlli VST2.
    class LanguageSelector final : public juce::ComboBox
    {
    public:
        LanguageSelector()
        {
            setComponentID("language");
            setLookAndFeel(&appearance);
            addSectionHeading("Lingua / Language");
            addItem("Italiano", int(Language::italian));
            addItem("English", int(Language::english));
            setWantsKeyboardFocus(true);
            setHasFocusOutline(true);
            setScrollWheelEnabled(false);
        }

        ~LanguageSelector() override
        {
            hidePopup();
            setLookAndFeel(nullptr);
        }

    private:
        struct Appearance final : juce::LookAndFeel_V4
        {
            Appearance()
            {
                setColour(juce::PopupMenu::backgroundColourId, card);
                setColour(juce::PopupMenu::textColourId, text);
                setColour(juce::PopupMenu::headerTextColourId, soft);
                setColour(juce::PopupMenu::highlightedBackgroundColourId, mint);
                setColour(juce::PopupMenu::highlightedTextColourId, ink);
            }

            void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override
            {
                label.setBounds(0, 0, 0, box.getHeight());
            }

            juce::PopupMenu::Options getOptionsForComboBoxPopupMenu(juce::ComboBox& box, juce::Label&) override
            {
                return juce::PopupMenu::Options().withTargetComponent(&box).withParentComponent(box.getParentComponent())
                    .withMinimumWidth(184).withStandardItemHeight(32).withMaximumNumColumns(1)
                    .withInitiallySelectedItem(box.getSelectedId());
            }

            void drawComboBox(juce::Graphics& g, int w, int h, bool down, int, int, int, int,
                              juce::ComboBox& box) override
            {
                const auto area = box.getLocalBounds().toFloat().reduced(0.5f);
                g.setColour(down || box.isPopupActive() ? line : field);
                g.fillRoundedRectangle(area, 5);
                g.setColour(box.hasKeyboardFocus(true) || box.isMouseOver() ? mint : line);
                g.drawRoundedRectangle(area, 5, 1);
                const juce::Point<float> centre { 18, h / 2.0f };
                juce::Path gear;
                for (int i = 0; i < 32; ++i)
                {
                    const float radius = i % 4 < 2 ? 10.0f : 7.6f;
                    const auto point = centre.getPointOnCircumference(radius, (i - 0.5f) * juce::MathConstants<float>::pi / 16);
                    if (i == 0) gear.startNewSubPath(point);
                    else gear.lineTo(point);
                }
                gear.closeSubPath();
                gear.setUsingNonZeroWinding(false);
                gear.addEllipse(centre.x - 3.8f, centre.y - 3.8f, 7.6f, 7.6f);
                g.setColour(mint);
                g.fillPath(gear);
                g.setColour(text);
                g.setFont(juce::FontOptions(15.0f));
                g.drawText(box.getSelectedId() == int(Language::english) ? "EN" : "IT",
                           30, 0, w - 35, h, juce::Justification::centred);
            }
        } appearance;
    };
}
