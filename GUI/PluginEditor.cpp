#include "PluginEditor.h"
#include "Source/PluginProcessor.h"

namespace
{
    constexpr std::array<parallax::Key, parallax::count> order {
        parallax::width, parallax::motion, parallax::depth, parallax::rate, parallax::rateSync,
        parallax::character, parallax::bassMono, parallax::transientPreserve, parallax::monoSafe,
        parallax::mix, parallax::outputGain
    };

    juce::Rectangle<int> row(size_t i)
    {
        return { i < 6 ? 28 : 392, 94 + int(i % 6) * 55, 324, 51 };
    }

    const juce::Colour accent { 0xff7ee8cf };
    const juce::Colour panel { 0xff202431 };
}

ParallaxEditor::ParallaxEditor(ParallaxProcessor& processor)
    : AudioProcessorEditor(processor)
{
    auto& state = processor.parameters;
    for (const auto key : order)
    {
        const auto& d = parallax::definitions[key];
        if (key == parallax::character || key == parallax::rateSync)
        {
            auto& box = key == parallax::character ? character : sync;
            auto& binding = key == parallax::character ? characterBinding : syncBinding;
            box.setTitle(d.name);
            box.setComponentID(d.id);
            box.addItemList(state.getParameter(d.id)->getAllValueStrings(), 1);
            box.setColour(juce::ComboBox::backgroundColourId, panel);
            addAndMakeVisible(box);
            binding = std::make_unique<State::ComboBoxAttachment>(state, d.id, box);
        }
        else if (key == parallax::monoSafe)
        {
            safe.setComponentID(d.id);
            safe.setColour(juce::ToggleButton::tickColourId, accent);
            addAndMakeVisible(safe);
            safeBinding = std::make_unique<State::ButtonAttachment>(state, d.id, safe);
        }
        else
        {
            sliders[key] = std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal,
                                                          juce::Slider::TextBoxRight);
            auto& slider = *sliders[key];
            slider.setTitle(d.name);
            slider.setComponentID(d.id);
            slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 84, 24);
            slider.setColour(juce::Slider::thumbColourId, accent);
            slider.setColour(juce::Slider::trackColourId, accent.darker(0.35f));
            slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            addAndMakeVisible(slider);
            bindings[key] = std::make_unique<State::SliderAttachment>(state, d.id, slider);
            slider.setTextValueSuffix(juce::String(" ") + d.unit);
        }
    }
    setSize(744, 464);
}

void ParallaxEditor::resized()
{
    for (size_t i = 0; i < order.size(); ++i)
    {
        const auto key = order[i];
        auto area = row(i);
        if (key == parallax::monoSafe)
            safe.setBounds(area);
        else if (key == parallax::character || key == parallax::rateSync)
            (key == parallax::character ? character : sync).setBounds(area.removeFromBottom(29));
        else
            sliders[key]->setBounds(area.removeFromBottom(30));
    }
}

void ParallaxEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff141722));
    g.setColour(accent);
    g.setFont(26.0f);
    g.drawText("Parallax", 24, 10, 170, 34, juce::Justification::centredLeft);
    g.setFont(14.0f);
    g.drawText("0 campioni di latenza", 475, 14, 242, 28, juce::Justification::centredRight);
    for (const int x : { 12, 376 })
    {
        g.setColour(panel);
        g.fillRoundedRectangle(float(x), 55, 356, 377, 10);
        g.setColour(accent);
        g.drawText(x == 12 ? "SPAZIO E MOVIMENTO" : "PROTEZIONE E USCITA",
                   x + 16, 63, 310, 22, juce::Justification::centredLeft);
    }
    g.setColour(juce::Colours::white);
    for (size_t i = 0; i < order.size(); ++i)
        if (order[i] != parallax::monoSafe)
            g.drawText(parallax::definitions[order[i]].name, row(i).removeFromTop(20),
                       juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xffc7cfdf));
    g.drawText("Fase 4   /   Sul segnale diretto agisce Output Gain. Gli altri controlli sono automatizzabili.",
               24, 434, 696, 25, juce::Justification::centredLeft);
}
