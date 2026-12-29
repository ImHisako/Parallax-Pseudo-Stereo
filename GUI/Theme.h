#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace parallax::ui
{
    inline const juce::Colour ink { 0xff10141e }, card { 0xff1b2332 }, field { 0xff0f1622 },
        line { 0xff39465e }, text { 0xfff0f5ff }, soft { 0xffb5c5dc }, mint { 0xff83efd0 },
        copper { 0xffffbd79 }, lilac { 0xffc2b5ff };
    inline constexpr int width = 1040, height = 720;
    inline void label(juce::Graphics& g, const juce::String& s, int x, int y, int w,
                      juce::Colour colour = text, float size = 14, int align = juce::Justification::centredLeft)
    {
        g.setColour(colour);
        g.setFont(size);
        g.drawText(s, x, y, w, 22, align);
    }
    inline void panel(juce::Graphics& g, int x, int y, int w, int h)
    {
        g.setColour(card);
        g.fillRoundedRectangle(float(x), float(y), float(w), float(h), 12);
    }
}
