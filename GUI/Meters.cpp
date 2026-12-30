#include "Meters.h"
#include "Theme.h"
#include "Source/PluginProcessor.h"

namespace u = parallax::ui;

ParallaxMeters::ParallaxMeters(ParallaxProcessor& owner) : plugin(owner)
{
    setComponentID("meters");
    for (int i = 0; i < n; ++i)
        window[i] = 0.5f - 0.5f * std::cos(juce::MathConstants<float>::twoPi * i / n);
    db.fill(-96);
    plugin.meters().start();
}

ParallaxMeters::~ParallaxMeters() { plugin.meters().stop(); }

void ParallaxMeters::setLanguage(u::Strings strings)
{
    tr = strings;
    setTitle(tr("Analisi stereo", "Stereo analysis"));
    setTooltip(tr("Goniometro e correlazione prima dell'ascolto mono. Spettro dei canali in uscita. "
                  "Riduzione del Side e attenuazione del limiter sono indicate separatamente.",
                  "Goniometer and correlation before Mono Check. Spectrum of the output channels. "
                  "Side reduction and limiter gain reduction are shown separately."));
    describe();
}

void ParallaxMeters::refresh()
{
    auto& feed = plugin.meters();
    const float rate = feed.sampleRate.load(std::memory_order_acquire);
    if (sampleRate != rate)
    {
        sampleRate = rate;
        samples = {};
        cursor = 0;
    }
    const auto count = feed.drain([this](auto point)
    {
        samples[cursor] = point;
        cursor = (cursor + 1) % n;
    });
    if (count == 0)
    {
        if (++idle != 8)
            return;
        samples = {};
        db.fill(-96);
        correlation = {};
        shrink = limiting = 0;
    }
    else
    {
        idle = 0;
        correlation = plugin.meterReading();
        shrink = std::max(shrink * 0.87f, 100 * (1 - feed.widthFloor.exchange(1)));
        limiting = std::max(limiting * 0.87f, -juce::Decibels::gainToDecibels(feed.gainFloor.exchange(1)));
        analyse();
    }
    describe();
}

void ParallaxMeters::describe()
{
    setDescription(tr("Correlazione ", "Correlation ") + (correlation.valid ? juce::String(correlation.value, 2)
                                                      : tr("non disponibile", "unavailable"))
                   + tr(", riduzione larghezza ", ", width reduction ") + juce::String(shrink, 1)
                   + tr(" percento, limiter ", " percent, limiter ") + juce::String(limiting, 1) + " dB");
    repaint();
}

void ParallaxMeters::analyse()
{
    std::array<float, n / 2> power {};
    float peak = 0.04f;
    for (int channel = 0; channel < 2; ++channel)
    {
        for (int i = 0; i < n; ++i)
        {
            const auto v = samples[(cursor + i) % n];
            peak = std::max({ peak, std::abs(v.scene.left), std::abs(v.scene.right) });
            work[i] = window[i] * (channel == 0 ? v.output.left : v.output.right);
        }
        fft.performFrequencyOnlyForwardTransform(work.data(), true);
        for (int i = 0; i < n / 2; ++i)
            power[i] += work[i] * work[i];
    }
    scopeScale = 56.0f / peak;
    for (int i = 0; i < n / 2; ++i)
    {
        const auto level = juce::Decibels::gainToDecibels(4.0f / n * std::sqrt(0.5f * power[i]), -96.0f);
        db[i] = std::max(level, db[i] - 3.0f);
    }
}

int ParallaxMeters::peakBin() const noexcept
{
    return int(std::max_element(db.begin() + 1, db.end()) - db.begin());
}

void ParallaxMeters::paint(juce::Graphics& g)
{
    u::panel(g, 0, 0, 212, 184);
    u::panel(g, 222, 0, 466, 184);
    u::panel(g, 698, 0, 310, 184);
    u::label(g, tr("GONIOMETRO", "GONIOMETER"), 16, 8, 177, u::soft, 13);
    g.setColour(u::line);
    g.drawEllipse(44, 44, 124, 124, 1);
    g.drawEllipse(75, 75, 62, 62, 1);
    g.drawLine(106, 40, 106, 172);
    g.drawLine(37, 106, 175, 106);
    g.drawLine(62, 62, 150, 150);
    g.drawLine(150, 62, 62, 150);
    u::label(g, "L", 47, 42, 18, u::soft, 12);
    u::label(g, "R", 156, 42, 18, u::soft, 12);
    g.setColour(u::mint.withAlpha(0.45f));
    for (const auto& s : samples)
    {
        const float m = (s.scene.left + s.scene.right) * 0.5f;
        const float side = (s.scene.right - s.scene.left) * 0.5f;
        if (std::abs(m) + std::abs(side) > 1.e-6f)
            g.fillEllipse(105 + side * scopeScale, 105 - m * scopeScale, 2, 2);
    }

    u::label(g, tr("SPETTRO DI USCITA", "OUTPUT SPECTRUM"), 238, 8, 205, u::soft, 13);
    u::label(g, juce::String(sampleRate / 1000, 1) + " kHz", 555, 8, 116, u::soft, 13,
             juce::Justification::centredRight);
    const auto xAt = [](float hz) { return 272 + 396 * std::log10(hz / 20) / 3; };
    for (int i = 0; i <= 4; ++i)
    {
        u::label(g, juce::String(-20 * i), 236, 32 + 28 * i, 34, u::soft, 12);
        g.setColour(u::line);
        g.drawLine(272, 43.0f + 28 * i, 668, 43.0f + 28 * i);
    }
    for (int hz : { 20, 100, 500, 2000, 10000, 20000 })
    {
        const float x = xAt(float(hz));
        g.setColour(u::line);
        g.drawLine(x, 43, x, 155);
        u::label(g, hz < 1000 ? juce::String(hz) : juce::String(hz / 1000) + "k",
                 int(x) - 18, 156, 36, u::soft, 12, juce::Justification::centred);
    }
    juce::Path curve;
    curve.startNewSubPath(272, 155);
    float endX = 272;
    for (int i = 1; i < n / 2; ++i)
    {
        const float hz = sampleRate * i / n;
        if (hz > 20000) break;
        if (hz < 20) continue;
        endX = xAt(hz);
        curve.lineTo(endX, 43 - 1.4f * juce::jlimit(-80.0f, 0.0f, db[i]));
    }
    g.setColour(u::lilac);
    g.strokePath(curve, juce::PathStrokeType(1.7f));
    curve.lineTo(endX, 155);
    curve.closeSubPath();
    g.setGradientFill(juce::ColourGradient(u::lilac.withAlpha(0.45f), 0, 43,
                                            u::lilac.withAlpha(0.03f), 0, 155, false));
    g.fillPath(curve);

    const auto right = juce::Justification::centredRight;
    u::label(g, tr("CORRELAZIONE L/R", "L/R CORRELATION"), 714, 8, 190, u::soft, 13);
    u::label(g, correlation.valid ? juce::String(correlation.value, 2) : juce::String("--"),
             910, 8, 82, u::text, 16, right);
    g.setColour(u::copper.darker(0.35f));
    g.fillRect(714, 41, 139, 6);
    g.setColour(u::mint.darker(0.35f));
    g.fillRect(853, 41, 139, 6);
    if (correlation.valid)
    {
        g.setColour(u::text);
        g.fillRect(851 + juce::roundToInt(137 * correlation.value), 36, 4, 16);
    }
    u::label(g, "-1", 714, 49, 40, u::soft, 12);
    u::label(g, "0", 849, 49, 25, u::soft, 12);
    u::label(g, "+1", 949, 49, 43, u::soft, 12, right);
    const auto bar = [&](int y, const juce::String& name, juce::String value, float ratio, juce::Colour colour)
    {
        u::label(g, name, 714, y, 198, u::text, 14);
        u::label(g, value, 905, y, 87, colour, 15, right);
        g.setColour(u::field);
        g.fillRoundedRectangle(714, float(y + 29), 278, 6, 3);
        g.setColour(colour);
        g.fillRoundedRectangle(714, float(y + 29), 278 * juce::jlimit(0.0f, 1.0f, ratio), 6, 3);
    };
    bar(78, tr("Riduzione larghezza", "Width reduction"), juce::String(shrink, 1) + " %", shrink / 100, u::mint);
    bar(128, tr("Riduzione limiter", "Limiter reduction"), juce::String(limiting, 1) + " dB", limiting / 12, u::copper);
}
