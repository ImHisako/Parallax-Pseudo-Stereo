#pragma once

#include "Presets/Bank.h"
#include "Theme.h"

// La lista resta dentro l'editor. Il menu nativo di JUCE ignora i rilasci
// nei primi 250 ms e invia la scelta in un secondo giro del message loop.
class ParallaxPresetBox final : public juce::ComboBox
{
public:
    ParallaxPresetBox()
    {
        // Il focus deve restare sulla lista fino a mouseDown, altrimenti il
        // secondo clic la chiude per perdita di focus e subito dopo la riapre.
        setMouseClickGrabsKeyboardFocus(false);
        setInterceptsMouseClicks(true, false);
    }

    class List final : public juce::Component
    {
    public:
        explicit List(ParallaxPresetBox& owner) : box(owner)
        {
            namespace u = parallax::ui;
            setComponentID("presetList");
            setTitle("Preset di fabbrica");
            for (int i = 0; i < parallax::Bank::programs; ++i)
            {
                auto& row = rows[size_t(i)];
                row.setComponentID("preset" + juce::String(i));
                row.setColour(juce::TextButton::buttonColourId, u::field);
                row.setColour(juce::TextButton::buttonOnColourId, u::mint);
                row.setColour(juce::TextButton::textColourOffId, u::text);
                row.setColour(juce::TextButton::textColourOnId, u::ink);
                row.setWantsKeyboardFocus(true);
                row.setHasFocusOutline(true);
                row.onClick = [this, i] { choose(i); };
                addAndMakeVisible(row);
            }
        }

        void open()
        {
            const int selected = box.getSelectedItemIndex();
            for (int i = 0; i < parallax::Bank::programs; ++i)
            {
                auto& row = rows[size_t(i)];
                row.setButtonText(box.getItemText(i));
                row.setToggleState(i == selected, juce::dontSendNotification);
                row.setBounds(4, 4 + 32 * i, getWidth() - 8, 31);
            }
            setVisible(true);
            toFront(false);
            focus(std::max(0, selected));
        }

        void close()
        {
            const bool restore = hasKeyboardFocus(true);
            setVisible(false);
            box.hidePopup();
            if (restore && box.isShowing()) box.grabKeyboardFocus();
        }

        void paint(juce::Graphics& g) override
        {
            g.setColour(parallax::ui::line);
            g.fillRoundedRectangle(getLocalBounds().toFloat(), 6);
        }

        void focusOfChildComponentChanged(FocusChangeType) override
        {
            if (isVisible() && ! hasKeyboardFocus(true)) close();
        }

        bool keyPressed(const juce::KeyPress& key) override
        {
            const auto code = key.getKeyCode();
            if (code == juce::KeyPress::escapeKey) close();
            else if (code == juce::KeyPress::returnKey) choose(highlighted);
            else if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)
                focus((highlighted + (code == juce::KeyPress::upKey ? -1 : 1)
                       + parallax::Bank::programs) % parallax::Bank::programs);
            else return false;
            return true;
        }

    private:
        void focus(int i)
        {
            highlighted = i;
            if (isShowing()) rows[size_t(i)].grabKeyboardFocus();
        }

        void choose(int i)
        {
            close();
            box.setSelectedItemIndex(i, juce::sendNotificationSync);
        }

        ParallaxPresetBox& box;
        std::array<juce::TextButton, parallax::Bank::programs> rows;
        int highlighted = 0;
    };

    void showPopup() override
    {
        if (isEnabled()) list.open();
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        if (list.isVisible() && ! event.mods.isPopupMenu())
            list.close();
        else
            juce::ComboBox::mouseDown(event);
    }

    List list { *this };
};
