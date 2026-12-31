#include "Bank.h"
#include "ParallaxFactory.h"
#include <charconv>
#include <cmath>

namespace parallax
{
    namespace
    {
        bool parseValues(const juce::XmlElement& xml, Patch& result, bool partial)
        {
            if (xml.getFirstChildElement() != nullptr)
                return false;
            int attributes = 1; // name per la banca, version per il file utente
            Patch candidate {};
            for (size_t i = 0; i < definitions.size(); ++i)
            {
                const auto& d = definitions[i];
                if (partial && ! xml.hasAttribute(d.id))
                {
                    candidate[i] = d.initial;
                    continue;
                }
                const auto text = xml.getStringAttribute(d.id);
                const auto* begin = text.toRawUTF8();
                const auto* end = begin + text.getNumBytesAsUTF8();
                float value = 0;
                const auto parsed = std::from_chars(begin, end, value);
                if (parsed.ec != std::errc{} || parsed.ptr != end || ! std::isfinite(value)
                    || value < d.low || value > d.high
                    || std::abs(std::round(value / d.step) * d.step - value) > 0.0001f)
                    return false;
                candidate[i] = value;
                ++attributes;
            }
            if (attributes != xml.getNumAttributes())
                return false;
            result = candidate;
            return true;
        }

        bool same(const Patch& a, const Patch& b) noexcept
        {
            for (size_t i = 0; i < a.size(); ++i)
                if (std::abs(a[i] - b[i]) > 0.0005f)
                    return false;
            return true;
        }
    }

    Bank::Bank(State& state)
    {
        names[0] = "Init";
        for (size_t i = 0; i < definitions.size(); ++i)
        {
            params[i] = state.getParameter(definitions[i].id);
            raw[i] = state.getRawParameterValue(definitions[i].id);
            patches[0][i] = definitions[i].initial;
        }
        // Risorsa incorporata a configurazione avvenuta. Nessun file da aprire in playback.
        const auto xml = juce::parseXML(juce::String::fromUTF8(bankXml));
        if (! xml || ! xml->hasTagName("ParallaxBank"))
            return;
        int index = 1;
        for (auto* child : xml->getChildIterator())
        {
            if (index >= programs || ! child->hasTagName("Preset")
                || ! parseValues(*child, patches[size_t(index)], true))
                return;
            names[size_t(index++)] = child->getStringAttribute("name");
        }
    }

    Patch Bank::capture() const noexcept
    {
        Patch result;
        for (size_t i = 0; i < result.size(); ++i)
        {
            const auto v = raw[i]->load(std::memory_order_relaxed);
            // Stessa precisione centesimale del preset anche dopo il passaggio
            // per i valori normalizzati della DAW (es. 30.0000019 per 30%).
            result[i] = i >= sceneOn ? std::round(v * 100) / 100.0f : v;
        }
        return result;
    }

    void Bank::apply(const Patch& values, bool gestures)
    {
        for (size_t i = 0; i < values.size(); ++i)
        {
            auto* p = params[i];
            if (std::abs(raw[i]->load(std::memory_order_relaxed) - values[i]) < 0.0005f)
                continue;
            if (gestures) p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(values[i]));
            if (gestures) p->endChangeGesture();
        }
    }

    int Bank::current() const noexcept
    {
        const auto patch = capture();
        for (int i = 0; i < programs; ++i)
            if (same(patch, patches[size_t(i)]))
                return i;
        return -1;
    }

    juce::String Bank::encode(const Patch& values)
    {
        juce::XmlElement xml("ParallaxPreset");
        xml.setAttribute("version", 8);
        for (size_t i = 0; i < values.size(); ++i)
            xml.setAttribute(definitions[i].id, juce::String(values[i], 2));
        return xml.toString();
    }

    bool Bank::decode(const juce::String& text, Patch& result)
    {
        if (text.isEmpty() || text.getNumBytesAsUTF8() > 65536 || text.contains("<!"))
            return false;
        const auto xml = juce::parseXML(text);
        if (! xml || ! xml->hasTagName("ParallaxPreset")) return false;
        const auto version = xml->getStringAttribute("version");
        if (version == "1" || version == "2" || version == "3" || version == "4" || version == "5" || version == "6" || version == "7")
        {
            const int expected = version == "1" ? fullAutoPan : version == "2" ? spatialMode
                               : version == "3" ? neuralStereo : version == "4" ? fixedPan
                               : version == "5" ? sceneOn : version == "6" ? rotationMode : multiMode;
            if (xml->getNumAttributes() != 1 + expected) return false;
            for (int i = expected; i < count; ++i)
                xml->setAttribute(definitions[i].id, double(definitions[i].initial));
        }
        else if (version != "8") return false;
        return parseValues(*xml, result, false);
    }
}
