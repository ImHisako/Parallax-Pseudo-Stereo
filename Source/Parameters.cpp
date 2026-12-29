#include "Parameters.h"
#include <charconv>
#include <cmath>

namespace parallax
{
    namespace
    {
        constexpr int schemaVersion = 1;
    }

    State::ParameterLayout makeLayout()
    {
        State::ParameterLayout layout;
        for (size_t i = 0; i < definitions.size(); ++i)
        {
            const auto& d = definitions[i];
            const juce::ParameterID id { d.id, 1 };
            if (i == monoSafe)
                layout.add(std::make_unique<juce::AudioParameterBool>(id, d.name, d.initial != 0));
            else if (i == character || i == rateSync)
            {
                const auto options = i == character
                    ? juce::StringArray { "Natural", "Soft", "Diffuse" }
                    : juce::StringArray { "Free", "1/1", "1/2", "1/4", "1/8", "1/16" };
                layout.add(std::make_unique<juce::AudioParameterChoice>(id, d.name, options, int(d.initial)));
            }
            else
            {
                juce::NormalisableRange<float> range(d.low, d.high, d.step);
                if (i == rate || i == bassMono)
                    range.setSkewForCentre(i == rate ? 1.0f : 120.0f);
                const auto attributes = juce::AudioParameterFloatAttributes().withLabel(d.unit);
                layout.add(std::make_unique<juce::AudioParameterFloat>(id, d.name, range, d.initial, attributes));
            }
        }
        return layout;
    }

    void saveState(State& state, juce::MemoryBlock& destination)
    {
        auto tree = state.copyState();
        tree.setProperty("version", schemaVersion, nullptr);
        auto xml = tree.createXml();
        juce::AudioProcessor::copyXmlToBinary(*xml, destination);
    }

    bool restoreState(State& state, const void* data, int bytes)
    {
        if (data == nullptr || bytes < 9 || bytes > 65536)
            return false;

        const auto xml = juce::AudioProcessor::getXmlFromBinary(data, bytes);
        if (! xml || ! xml->hasTagName("ParallaxState")
            || xml->getStringAttribute("version") != juce::String(schemaVersion))
            return false;

        // Validare l'intero stato prima di cambiare anche un solo parametro.
        auto tree = juce::ValueTree::fromXml(*xml);
        if (tree.getNumChildren() != count)
            return false;
        for (const auto& d : definitions)
        {
            const auto child = tree.getChildWithProperty("id", d.id);
            if (! child.hasType("PARAM"))
                return false;
            const auto text = child["value"].toString();
            const auto* begin = text.toRawUTF8();
            const auto* end = begin + text.getNumBytesAsUTF8();
            float v = 0;
            const auto result = std::from_chars(begin, end, v);
            if (result.ec != std::errc{} || result.ptr != end || ! std::isfinite(v)
                || v < d.low || v > d.high || (d.step == 1 && v != std::floor(v)))
                return false;
        }
        state.replaceState(tree);
        return true;
    }
}
