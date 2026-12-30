#pragma once
#include "EditSession.h"
#include "DSP/Controls.h"
#include "Theme.h"
#include "Language.h"

class ParallaxDrawPad final : public juce::Component, public juce::SettableTooltipClient
{
public:
    ParallaxDrawPad(parallax::State& state, parallax::EditSession& history, bool selectShape = true)
        : edits(history), selector(selectShape ? state.getParameter("shape") : nullptr)
    {
        setComponentID("trajectory");
        setWantsKeyboardFocus(true);
        setHasFocusOutline(true);
        for (size_t i = 0; i < points.size(); ++i)
            points[i] = state.getParameter(parallax::definitions[parallax::curve0 + i].id);
    }

    void setLanguage(parallax::ui::Strings strings)
    {
        tr = strings;
        setTitle(tr("Disegna traiettoria", "Draw trajectory"));
        setTooltip(tr("Trascina per disegnare. Frecce orizzontali per scegliere il punto, verticali per cambiarlo. "
                      "Maiusc modifica dieci punti percentuali alla volta.",
                      "Drag to draw. Use left and right to select a point, up and down to adjust it. "
                      "Hold Shift for steps of ten percentage points."));
        describe();
    }

    ~ParallaxDrawPad() override { finish(); }

    void paint(juce::Graphics& g) override
    {
        namespace u = parallax::ui;
        const auto box = bounds();
        g.setColour(u::field);
        g.fillRoundedRectangle(getLocalBounds().toFloat(), 8);
        g.setColour(u::line);
        g.drawHorizontalLine(int(box.getCentreY()), box.getX(), box.getRight());
        juce::Path path;
        for (int i = 0; i <= 8; ++i)
        {
            const float x = box.getX() + i * box.getWidth() / 8;
            const float y = box.getBottom() - points[i % 8]->getValue() * box.getHeight();
            g.setColour(u::line);
            g.drawVerticalLine(int(x), box.getY(), box.getBottom());
            if (i == 0) path.startNewSubPath(x, y);
            else path.lineTo(x, y);
            const bool focus = i == selected && hasKeyboardFocus(true);
            g.setColour(focus ? u::copper : (i == 8 ? u::soft : u::lilac));
            const float radius = focus ? 6.0f : 4.0f;
            g.fillEllipse(x - radius, y - radius, 2 * radius, 2 * radius);
        }
        g.setColour(u::lilac);
        g.strokePath(path, juce::PathStrokeType(2));
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (previous != -1) return;
        edits.begin();
        activate();
        for (auto* p : points) p->beginChangeGesture();
        mouseDrag(e);
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        const auto box = bounds();
        const int next = juce::jlimit(0, 8, juce::roundToInt(8 * (e.position.x - box.getX()) / box.getWidth()));
        const float value = juce::jlimit(0.0f, 1.0f, (box.getBottom() - e.position.y) / box.getHeight());
        if (previous >= 0 && previous != next)
        {
            const int stride = previous < next ? 1 : -1;
            for (int i = previous + stride; i != next; i += stride)
                points[i % 8]->setValueNotifyingHost(previousValue + (value - previousValue)
                                                      * float(i - previous) / float(next - previous));
        }
        selected = next % 8;
        points[selected]->setValueNotifyingHost(value);
        previous = next;
        previousValue = value;
        describe();
    }

    void mouseUp(const juce::MouseEvent&) override { finish(); }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (previous != -1) return false;
        const auto code = key.getKeyCode();
        if (code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey)
            selected = (selected + (code == juce::KeyPress::leftKey ? 7 : 1)) % 8;
        else if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)
        {
            edits.begin();
            activate();
            auto* p = points[selected];
            const float step = key.getModifiers().isShiftDown() ? 0.05f : 0.005f;
            p->beginChangeGesture();
            p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->getValue()
                                            + (code == juce::KeyPress::upKey ? step : -step)));
            p->endChangeGesture();
            edits.end();
        }
        else return false;
        describe();
        return true;
    }

private:
    juce::Rectangle<float> bounds() const { return getLocalBounds().toFloat().reduced(12); }
    void describe()
    {
        setDescription(tr("Punto ", "Point ") + juce::String(selected + 1) + tr(" di 8, ", " of 8, ")
                       + juce::String(juce::roundToInt(200 * points[selected]->getValue() - 100))
                       + tr(" percento", " percent"));
        repaint();
    }
    void activate()
    {
        if (! selector) return;
        selector->beginChangeGesture();
        selector->setValueNotifyingHost(selector->convertTo0to1(float(parallax::Wave::draw)));
        selector->endChangeGesture();
    }
    void finish()
    {
        if (previous == -1) return;
        for (auto* point : points) point->endChangeGesture();
        edits.end();
        previous = -1;
    }
    parallax::ui::Strings tr;
    parallax::EditSession& edits;
    juce::RangedAudioParameter* selector;
    std::array<juce::RangedAudioParameter*, 8> points {};
    int previous = -1, selected = 0;
    float previousValue = 0;
};
