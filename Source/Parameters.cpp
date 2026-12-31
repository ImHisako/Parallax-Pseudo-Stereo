#include "Parameters.h"
#include <charconv>
#include <cmath>

namespace parallax
{
    namespace
    {
        constexpr int schemaVersion = 10;
    }

    State::ParameterLayout makeLayout()
    {
        State::ParameterLayout layout;
        for (size_t i = 0; i < definitions.size(); ++i)
        {
            const auto& d = definitions[i];
            const juce::ParameterID id { d.id, i >= multiMode ? 7 : i >= rotationMode ? 6 : i >= sceneOn ? 5 : i >= fixedPan ? 4 : i >= neuralStereo ? 3 : i >= spatialMode ? 2 : 1 };
            if (i == monoSafe || i == oneShot || i == trigger || i == monoCheck
                || i == autoMode || i == referenceMatch || i == fullAutoPan || i == panReverse
                || i == neuralStereo || i == artifactGuard || i == liveMode || i == fixedPan
                || (i >= sceneOn && i <= smartGuard) || i == rotationRestart || i == multiSync || i == multiAuto)
                layout.add(std::make_unique<juce::AudioParameterBool>(id, d.name, d.initial != 0));
            else if (i == character || i == rateSync || i == shape || i == spatialMode || i == scenePath
                     || i == rotationMode || i == rotationDirection || i == multiMode || isCopyPath(int(i)))
            {
                const auto options = i == character
                    ? juce::StringArray { "Natural", "Soft", "Diffuse" }
                    : i == rateSync ? juce::StringArray { "Free", "1/1", "1/2", "1/4", "1/8", "1/16" }
                    : i == spatialMode ? juce::StringArray { "Stereo", "3D Binaural", "4D Orbit", "8D Orbit", "Ambisonics" }
                    : i == scenePath ? juce::StringArray { "Fixed", "Orbit", "Figure eight", "Spiral", "Drift", "Draw" }
                    : i == multiMode ? juce::StringArray { "Off", "Double Orbit", "Quad Orbit", "Cross Orbit", "Swarm",
                                                          "Black Hole", "Voice Tornado", "Mirror Motion", "Chaos" }
                    : isCopyPath(int(i)) ? juce::StringArray { "Mode", "Orbit", "Figure eight", "Spiral", "Draw" }
                    : i == rotationMode ? juce::StringArray { "Original", "Shortest Path", "Full Rotation", "Multi Rotation",
                                                              "Infinite Orbit", "Boomerang", "Vortex" }
                    : i == rotationDirection ? juce::StringArray { "Counterclockwise", "Clockwise" }
                    : juce::StringArray { "Sine", "Triangle", "Square", "Random", "Draw" };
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

    void saveState(State& state, juce::MemoryBlock& destination, const std::array<float, count>* pending)
    {
        auto tree = state.copyState();
        if (pending != nullptr)
            for (size_t i = 0; i < definitions.size(); ++i)
                tree.getChildWithProperty("id", definitions[i].id).setProperty("value", (*pending)[i], nullptr);
        tree.setProperty("version", schemaVersion, nullptr);
        auto xml = tree.createXml();
        juce::AudioProcessor::copyXmlToBinary(*xml, destination);
    }

    bool restoreState(State& state, const void* data, int bytes)
    {
        if (data == nullptr || bytes < 9 || bytes > 65536)
            return false;

        const auto xml = juce::AudioProcessor::getXmlFromBinary(data, bytes);
        if (! xml || ! xml->hasTagName("ParallaxState"))
            return false;
        const auto version = xml->getStringAttribute("version");
        if (version != "1" && version != "2" && version != "3" && version != "4"
            && version != "5" && version != "6" && version != "7" && version != "8" && version != "9" && version != juce::String(schemaVersion))
            return false;

        // Validare l'intero stato prima di cambiare anche un solo parametro.
        auto tree = juce::ValueTree::fromXml(*xml);
        const int expected = version == "1" ? shape : version == "2" ? autoMode
                           : version == "3" ? fullAutoPan : version == "4" ? spatialMode
                           : version == "5" ? neuralStereo : version == "6" ? fixedPan
                           : version == "7" ? sceneOn : version == "8" ? rotationMode : version == "9" ? multiMode : count;
        if (tree.getNumChildren() != expected)
            return false;
        for (int i = 0; i < count; ++i)
        {
            const auto& d = definitions[i];
            if (i >= expected)
            {
                juce::ValueTree added("PARAM");
                added.setProperty("id", d.id, nullptr);
                added.setProperty("value", d.initial, nullptr);
                tree.appendChild(added, nullptr);
                continue;
            }
            const auto child = tree.getChildWithProperty("id", d.id);
            if (! child.hasType("PARAM"))
                return false;
            const auto text = child["value"].toString();
            const auto* begin = text.toRawUTF8();
            const auto* end = begin + text.getNumBytesAsUTF8();
            float v = 0;
            const auto result = std::from_chars(begin, end, v);
            // Il passaggio JUCE 0..1 -> valore fisico può restituire, per esempio,
            // 30.0000019 per un livello intero. Ammetti solo l'errore di arrotondamento.
            if (result.ec != std::errc{} || result.ptr != end || ! std::isfinite(v)
                || v < d.low || v > d.high || (d.step == 1 && std::abs(v - std::round(v)) > 0.00005f))
                return false;
        }
        tree.setProperty("version", schemaVersion, nullptr);
        state.replaceState(tree);
        return true;
    }
}
