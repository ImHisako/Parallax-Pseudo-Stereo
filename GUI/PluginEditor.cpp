#include "PluginEditor.h"
#include "Source/PluginProcessor.h"

namespace
{
    namespace p = parallax;
    constexpr std::array<p::Key, p::curve0> order {
        p::width, p::character, p::transientPreserve, p::bassMono, p::mix, p::outputGain,
        p::motion, p::depth, p::shape, p::rateSync, p::rate, p::phaseOffset,
        p::lowMotion, p::highMotion, p::humanize, p::oneShot, p::trigger, p::monoSafe,
        p::monoCheck
    };

    juce::Rectangle<int> row(size_t i)
    {
        if (order[i] == p::monoCheck)
            return { 645, 12, 134, 32 };
        return { 24 + int(i / 6) * 260, 87 + int(i % 6) * 49, 228, 46 };
    }

    const juce::Rectangle<int> graph { 30, 431, 736, 106 };
    const juce::Colour accent { 0xff7ee8cf }, panel { 0xff202431 }, muted { 0xffb7c1d9 };
}

ParallaxEditor::ParallaxEditor(ParallaxProcessor& owner)
    : AudioProcessorEditor(owner), plugin(owner)
{
    auto& state = plugin.parameters;
    for (const auto key : order)
    {
        const auto& d = p::definitions[key];
        if (key == p::character || key == p::rateSync || key == p::shape)
        {
            auto box = std::make_unique<juce::ComboBox>();
            box->addItemList(state.getParameter(d.id)->getAllValueStrings(), 1);
            box->setColour(juce::ComboBox::backgroundColourId, panel);
            choices[key] = std::make_unique<State::ComboBoxAttachment>(state, d.id, *box);
            controls[key] = std::move(box);
        }
        else if (key == p::trigger || key == p::monoSafe || key == p::oneShot || key == p::monoCheck)
        {
            std::unique_ptr<juce::Button> button;
            if (key == p::trigger)
            {
                auto action = std::make_unique<juce::TextButton>("Trigger   /   Riavvia One Shot");
                action->setClickingTogglesState(true);
                action->setColour(juce::TextButton::buttonOnColourId, accent.darker(0.65f));
                button = std::move(action);
            }
            else
            {
                button = std::make_unique<juce::ToggleButton>(d.name);
                button->setColour(juce::ToggleButton::tickColourId, accent);
            }
            buttons[key] = std::make_unique<State::ButtonAttachment>(state, d.id, *button);
            controls[key] = std::move(button);
        }
        else
        {
            auto slider = std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal,
                                                          juce::Slider::TextBoxRight);
            slider->setTextBoxStyle(juce::Slider::TextBoxRight, false, 78, 24);
            slider->setColour(juce::Slider::thumbColourId, accent);
            slider->setColour(juce::Slider::trackColourId, accent.darker(0.35f));
            slider->setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            sliders[key] = std::make_unique<State::SliderAttachment>(state, d.id, *slider);
            slider->setTextValueSuffix(juce::String(" ") + d.unit);
            controls[key] = std::move(slider);
        }
        controls[key]->setTitle(d.name);
        controls[key]->setComponentID(d.id);
        addAndMakeVisible(*controls[key]);
    }
    for (size_t i = 0; i < points.size(); ++i)
        points[i] = state.getParameter(p::definitions[p::curve0 + i].id);
    setSize(796, 558);
    startTimerHz(25);
}

ParallaxEditor::~ParallaxEditor()
{
    stopTimer();
    finishDrawing();
}

void ParallaxEditor::timerCallback()
{
    repaint(230, 0, 400, 55);
    repaint(graph.expanded(6));
}

void ParallaxEditor::resized()
{
    for (size_t i = 0; i < order.size(); ++i)
    {
        auto area = row(i);
        const auto key = order[i];
        controls[key]->setBounds(buttons[key] ? area.withSizeKeepingCentre(area.getWidth(), 30)
                                               : area.removeFromBottom(26));
    }
}

void ParallaxEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff141722));
    g.setColour(accent);
    g.setFont(26.0f);
    g.drawText("Parallax", 24, 10, 168, 34, juce::Justification::centredLeft);
    g.setFont(14.0f);
    const auto reading = plugin.meterReading();
    g.setColour(muted);
    g.drawText("Correlazione L/R", 230, 7, 132, 21, juce::Justification::centredLeft);
    g.drawText(reading.valid ? juce::String(reading.value, 2) : juce::String("--"),
               235, 26, 108, 20, juce::Justification::centredLeft);
    g.drawText("-1", 350, 26, 30, 20, juce::Justification::centredLeft);
    g.drawText("0", 460, 26, 30, 20, juce::Justification::centred);
    g.drawText("+1", 570, 26, 30, 20, juce::Justification::centredRight);
    g.setColour(juce::Colour(0xffae5968));
    g.fillRect(355, 16, 120, 6);
    g.setColour(accent.darker(0.5f));
    g.fillRect(475, 16, 120, 6);
    if (reading.valid)
    {
        g.setColour(juce::Colours::white);
        g.fillRect(473 + juce::roundToInt(120 * reading.value), 11, 4, 16);
    }

    const char* headings[] { "SPAZIO E USCITA", "MOVIMENTO", "BANDE E PROTEZIONE" };
    for (int i = 0; i < 3; ++i)
    {
        const int x = 12 + i * 260;
        g.setColour(panel);
        g.fillRoundedRectangle(float(x), 55, 252, 330, 9);
        g.setColour(accent);
        g.drawText(headings[i], x + 12, 61, 228, 22, juce::Justification::centredLeft);
    }
    g.setColour(juce::Colours::white);
    for (size_t i = 0; i < order.size(); ++i)
        if (! buttons[order[i]])
            g.drawText(p::definitions[order[i]].name, row(i).removeFromTop(19),
                       juce::Justification::centredLeft);

    g.setColour(panel);
    g.fillRoundedRectangle(12, 395, 772, 151, 9);
    g.setColour(accent);
    g.drawText("DRAW", 24, 400, 80, 21, juce::Justification::centredLeft);
    g.setColour(muted);
    g.drawText("Trascina per disegnare un ciclo. Alza Motion per ascoltarlo.",
               101, 400, 663, 21, juce::Justification::centredRight);
    g.setColour(muted.withAlpha(0.22f));
    g.drawHorizontalLine(graph.getCentreY(), 30, 766);
    juce::Path path;
    for (int i = 0; i <= 8; ++i)
    {
        const int x = graph.getX() + i * graph.getWidth() / 8;
        const float y = graph.getBottom() - points[i % 8]->getValue() * graph.getHeight();
        g.setColour(muted.withAlpha(0.18f));
        g.drawVerticalLine(x, float(graph.getY()), float(graph.getBottom()));
        if (i == 0) path.startNewSubPath(float(x), y);
        else path.lineTo(float(x), y);
        g.setColour(i == 8 ? muted : accent);
        g.fillEllipse(float(x - 4), y - 4, 8, 8);
    }
    g.setColour(accent);
    g.strokePath(path, juce::PathStrokeType(2.0f));
}

void ParallaxEditor::mouseDown(const juce::MouseEvent& e)
{
    if (! graph.expanded(5).contains(e.getPosition()))
        return;
    auto* shapeParameter = plugin.parameters.getParameter("shape");
    shapeParameter->beginChangeGesture();
    shapeParameter->setValueNotifyingHost(shapeParameter->convertTo0to1(float(p::Wave::draw)));
    shapeParameter->endChangeGesture();
    drawing = true;
    for (auto* point : points)
        point->beginChangeGesture();
    mouseDrag(e);
}

void ParallaxEditor::mouseDrag(const juce::MouseEvent& e)
{
    if (! drawing)
        return;
    const int next = juce::jlimit(0, 8, juce::roundToInt(8.0f * (e.x - graph.getX()) / graph.getWidth()));
    const float value = juce::jlimit(0.0f, 1.0f, float(graph.getBottom() - e.y) / graph.getHeight());
    // Interpolare anche i nodi saltati durante un gesto rapido.
    if (previous != -1 && previous != next)
    {
        const int stride = previous < next ? 1 : -1;
        for (int i = previous + stride; i != next; i += stride)
            points[i % 8]->setValueNotifyingHost(previousValue + (value - previousValue)
                                                  * float(i - previous) / float(next - previous));
    }
    points[next % 8]->setValueNotifyingHost(value);
    previous = next;
    previousValue = value;
    repaint(graph.expanded(6));
}

void ParallaxEditor::mouseUp(const juce::MouseEvent&) { finishDrawing(); }

void ParallaxEditor::finishDrawing()
{
    if (drawing)
        for (auto* point : points)
            point->endChangeGesture();
    previous = -1;
    drawing = false;
}
