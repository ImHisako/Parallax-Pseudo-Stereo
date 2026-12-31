#include "Source/PluginProcessor.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace
{
    namespace p = parallax;

    void require(bool ok, const char* message)
    {
        if (! ok)
            throw std::runtime_error(message);
    }

    bool near(float actual, float expected)
    {
        return std::abs(actual - expected) < 0.0002f;
    }

    void change(ParallaxProcessor& plugin, p::Key key, float value)
    {
        auto* param = plugin.parameters.getParameter(p::definitions[key].id);
        param->beginChangeGesture();
        param->setValueNotifyingHost(param->convertTo0to1(value));
        param->endChangeGesture();
    }

    void parametersAndEditor()
    {
        ParallaxProcessor plugin;
        const char* ids[] = { "width", "motion", "rate", "depth", "character", "bassMono",
                              "transientPreserve", "monoSafe", "mix", "outputGain", "rateSync" };
        const float initial[] = { 100, 0, 0.25f, 50, 0, 120, 75, 1, 100, 0, 0 };
        require(plugin.getParameters().size() == p::count, "Numero parametri inatteso");
        std::unique_ptr<juce::AudioProcessorEditor> editor(plugin.createEditor());
        for (int i = 0; i < 11; ++i)
        {
            auto* param = plugin.parameters.getParameter(ids[i]);
            require(param && param->getParameterIndex() == i && param->isAutomatable(), ids[i]);
            require(near(plugin.parameters.getRawParameterValue(ids[i])->load(), initial[i]), ids[i]);
            require(editor->findChildWithID(ids[i]) != nullptr, "Controllo mancante");
        }
        auto* slider = dynamic_cast<juce::Slider*>(editor->findChildWithID("width"));
        for (int i = 11; i < p::count; ++i)
        {
            const auto& d = p::definitions[i];
            const auto* param = plugin.parameters.getParameter(d.id);
            require(param && param->getParameterIndex() == i && param->isAutomatable(), d.id);
            require(near(plugin.parameters.getRawParameterValue(d.id)->load(), d.initial), d.id);
            if (i < p::curve0 || i > p::curve7)
            {
                auto* parent = i < p::sceneOn ? editor.get() : editor->findChildWithID("scenePanel");
                require(parent && parent->findChildWithID(d.id) != nullptr, d.id);
            }
        }
        auto* box = dynamic_cast<juce::ComboBox*>(editor->findChildWithID("rateSync"));
        auto* toggle = dynamic_cast<juce::Button*>(editor->findChildWithID("monoSafe"));
        require(slider && box && toggle && box->getNumItems() == 6, "Binding dell'editor");
        change(plugin, p::width, 185);
        change(plugin, p::rateSync, 4);
        change(plugin, p::monoSafe, 0);
        require(near(float(slider->getValue()), 185) && box->getSelectedItemIndex() == 4
                && ! toggle->getToggleState(), "Automazione host verso editor");
        slider->setValue(20, juce::sendNotificationSync);
        require(near(plugin.parameters.getRawParameterValue("width")->load(), 20), "Editor verso host");
    }

    void stateRoundTrip()
    {
        ParallaxProcessor source, restored;
        const float values[] = { 180, 90, 0.63f, 42, 2, 222, 38, 0, 15, -12, 4,
                                 4, 225, 42, 1, 1, 15, 65, 1, -92, 40, 20, -32, 0, 30, -85, 95,
                                 1, 1, -19.5f, 1, 80, 1, 3, -120, 27, 1, 1, 1, 4.5f, 65, 1, -37,
                                 1, 1, 1, 1, 4, 0.65f, 66, 33, 62, 20,
                                 -30, 42, -55, 130, -25, 2.1f, 130, -30, 3.55f, 55,
                                 123, 5.5f, 0.45f, -120, 25, 4.2f, 28, 63, -7, -1.2f,
                                 80, 40, 0.63f, 78, 400, 0, 1.3f, 3, 5.2f, 1, 6, 1,
                                 6, 8, 0, 0, 82, 20, 2, 55, 40, 5, 1, -70, -45, 1, 75, 38, 1, -1,
                                 34, 57, 2, 35, 54, 4, 1, 11, 0, 3, 42, 75, 3, 1, 77, 5, 2, 36, 8, 5, 2,
                                 30, 2, 22, 3, -54, 1, -11, 4, 25, 2, 7, 3, 61, 1, -5, 2 };
        static_assert(std::size(values) == p::count);
        for (int i = 0; i < p::count; ++i)
            change(source, static_cast<p::Key>(i), values[i]);
        juce::MemoryBlock state;
        source.getStateInformation(state);
        restored.setStateInformation(state.getData(), int(state.getSize()));
        for (int i = 0; i < p::count; ++i)
        {
            const auto* id = p::definitions[size_t(i)].id;
            require(near(restored.parameters.getRawParameterValue(id)->load(), values[i]), id);
        }

        change(restored, p::width, 33);
        restored.setStateInformation(nullptr, 0);
        restored.setStateInformation(state.getData(), int(state.getSize() / 2));
        auto xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
        require(xml != nullptr, "Stato non leggibile");
        auto invalid = [&](const juce::XmlElement& bad)
        {
            juce::AudioProcessor::copyXmlToBinary(bad, state);
            restored.setStateInformation(state.getData(), int(state.getSize()));
            require(near(restored.parameters.getRawParameterValue("width")->load(), 33),
                    "Lo stato non valido ha sovrascritto i parametri");
        };
        xml->setAttribute("version", 99);
        invalid(*xml);
        xml->setAttribute("version", 1);
        invalid(*xml);
        auto legacy = juce::ValueTree::fromXml(*xml);
        for (int i = p::shape; i < p::count; ++i)
            legacy.removeChild(legacy.getChildWithProperty("id", p::definitions[i].id), nullptr);
        juce::AudioProcessor::copyXmlToBinary(*legacy.createXml(), state);
        restored.setStateInformation(state.getData(), int(state.getSize()));
        for (int i = 0; i < p::count; ++i)
        {
            const auto& d = p::definitions[i];
            require(near(restored.parameters.getRawParameterValue(d.id)->load(),
                         i < p::shape ? values[i] : d.initial), "Migrazione v1 non riuscita");
        }
        change(restored, p::width, 33);
        xml->setAttribute("version", 2);
        invalid(*xml);
        auto prior = juce::ValueTree::fromXml(*xml);
        for (int i = p::autoMode; i < p::count; ++i)
            prior.removeChild(prior.getChildWithProperty("id", p::definitions[i].id), nullptr);
        juce::AudioProcessor::copyXmlToBinary(*prior.createXml(), state);
        restored.setStateInformation(state.getData(), int(state.getSize()));
        for (int i = 0; i < p::count; ++i)
        {
            const auto& d = p::definitions[i];
            require(near(restored.parameters.getRawParameterValue(d.id)->load(),
                         i < p::autoMode ? values[i] : d.initial), "Migrazione v2 non riuscita");
        }
        change(restored, p::width, 33);
        xml->setAttribute("version", 3);
        invalid(*xml);
        auto v3 = juce::ValueTree::fromXml(*xml);
        for (int i = p::fullAutoPan; i < p::count; ++i)
            v3.removeChild(v3.getChildWithProperty("id", p::definitions[i].id), nullptr);
        change(restored, p::fullAutoPan, 1);
        juce::AudioProcessor::copyXmlToBinary(*v3.createXml(), state);
        restored.setStateInformation(state.getData(), int(state.getSize()));
        for (int i = 0; i < p::count; ++i)
        {
            const auto& d = p::definitions[i];
            require(near(restored.parameters.getRawParameterValue(d.id)->load(),
                         i < p::fullAutoPan ? values[i] : d.initial), "Migrazione v3 non riuscita");
        }
        change(restored, p::width, 33);
        xml->setAttribute("version", 4);
        invalid(*xml);
        auto v4 = juce::ValueTree::fromXml(*xml);
        for (int i = p::spatialMode; i < p::count; ++i)
            v4.removeChild(v4.getChildWithProperty("id", p::definitions[i].id), nullptr);
        change(restored, p::spatialMode, 4);
        juce::AudioProcessor::copyXmlToBinary(*v4.createXml(), state);
        restored.setStateInformation(state.getData(), int(state.getSize()));
        for (int i = 0; i < p::count; ++i)
        {
            const auto& d = p::definitions[i];
            require(near(restored.parameters.getRawParameterValue(d.id)->load(),
                         i < p::spatialMode ? values[i] : d.initial), "Migrazione v4 non riuscita");
        }
        change(restored, p::width, 33);
        xml->setAttribute("version", 5);
        invalid(*xml);
        auto v5 = juce::ValueTree::fromXml(*xml);
        for (int i = p::neuralStereo; i < p::count; ++i)
            v5.removeChild(v5.getChildWithProperty("id", p::definitions[i].id), nullptr);
        change(restored, p::neuralStereo, 1);
        juce::AudioProcessor::copyXmlToBinary(*v5.createXml(), state);
        restored.setStateInformation(state.getData(), int(state.getSize()));
        for (int i = 0; i < p::count; ++i)
        {
            const auto& d = p::definitions[i];
            require(near(restored.parameters.getRawParameterValue(d.id)->load(),
                         i < p::neuralStereo ? values[i] : d.initial), "Migrazione v5 non riuscita");
        }
        change(restored, p::width, 33);
        xml->setAttribute("version", 6);
        invalid(*xml);
        auto v6 = juce::ValueTree::fromXml(*xml);
        for (int i = p::fixedPan; i < p::count; ++i)
            v6.removeChild(v6.getChildWithProperty("id", p::definitions[i].id), nullptr);
        change(restored, p::fixedPan, 1);
        change(restored, p::voicePan, 100);
        juce::AudioProcessor::copyXmlToBinary(*v6.createXml(), state);
        restored.setStateInformation(state.getData(), int(state.getSize()));
        for (int i = 0; i < p::count; ++i)
        {
            const auto& d = p::definitions[i];
            require(near(restored.parameters.getRawParameterValue(d.id)->load(),
                         i < p::fixedPan ? values[i] : d.initial), "Migrazione v6 non riuscita");
        }
        xml->setAttribute("version", 7);
        legacy = juce::ValueTree::fromXml(*xml);
        for (int i = p::sceneOn; i < p::count; ++i)
            legacy.removeChild(legacy.getChildWithProperty("id", p::definitions[i].id), nullptr);
        juce::AudioProcessor::copyXmlToBinary(*legacy.createXml(), state);
        change(restored, p::objectEngine, 1);
        restored.setStateInformation(state.getData(), int(state.getSize()));
        for (int i = 0; i < p::count; ++i)
            require(near(restored.bank.capture()[i], i < p::sceneOn ? values[i] : p::definitions[i].initial),
                    "Migrazione v7 non riuscita");
        xml->setAttribute("version", 8);
        legacy = juce::ValueTree::fromXml(*xml);
        for (int i = p::rotationMode; i < p::count; ++i)
            legacy.removeChild(legacy.getChildWithProperty("id", p::definitions[i].id), nullptr);
        juce::AudioProcessor::copyXmlToBinary(*legacy.createXml(), state);
        change(restored, p::rotationMode, 6);
        restored.setStateInformation(state.getData(), int(state.getSize()));
        for (int i = 0; i < p::count; ++i)
            require(near(restored.bank.capture()[i], i < p::rotationMode ? values[i] : p::definitions[i].initial),
                    "Migrazione v8 non riuscita");
        change(restored, p::width, 33);
        xml->setAttribute("version", 9);
        legacy = juce::ValueTree::fromXml(*xml);
        for (int i = p::multiMode; i < p::count; ++i)
            legacy.removeChild(legacy.getChildWithProperty("id", p::definitions[i].id), nullptr);
        juce::AudioProcessor::copyXmlToBinary(*legacy.createXml(), state);
        change(restored, p::multiMode, 8);
        restored.setStateInformation(state.getData(), int(state.getSize()));
        for (int i = 0; i < p::count; ++i)
            require(near(restored.bank.capture()[i], i < p::multiMode ? values[i] : p::definitions[i].initial),
                    "Migrazione v9 non riuscita");
        change(restored, p::width, 33);
        xml->setAttribute("version", 10);
        xml->getFirstChildElement()->setAttribute("value", "nan");
        invalid(*xml);
        xml->getFirstChildElement()->setAttribute("value", 999);
        invalid(*xml);
        xml->deleteAllChildElements();
        invalid(*xml);
    }

    void smoothingAndTempo()
    {
        ParallaxProcessor plugin;
        p::ParameterSmoothing ramp(plugin.parameters);
        ramp.prepare(48000);
        change(plugin, p::width, 200);
        change(plugin, p::motion, 100);
        change(plugin, p::rate, 0.75f);
        change(plugin, p::depth, 0);
        change(plugin, p::character, 2);
        change(plugin, p::bassMono, 320);
        change(plugin, p::transientPreserve, 25);
        change(plugin, p::monoSafe, 0);
        change(plugin, p::mix, 0);
        change(plugin, p::outputGain, -12);
        change(plugin, p::phaseOffset, 90);
        change(plugin, p::humanize, 50);
        change(plugin, p::lowMotion, 70);
        change(plugin, p::highMotion, 30);
        change(plugin, p::monoCheck, 1);
        change(plugin, p::shape, 4);
        change(plugin, p::curve2, -100);
        change(plugin, p::oneShot, 1);
        change(plugin, p::trigger, 1);
        change(plugin, p::spatialMode, 3);
        change(plugin, p::azimuth, -35);
        change(plugin, p::elevation, 80);
        change(plugin, p::fixedPan, 1);
        change(plugin, p::voicePan, -100);
        ramp.updateTargets(0);
        auto advance = [&](int samples)
        {
            p::Controls last {};
            for (int i = 0; i < samples; ++i)
                last = ramp.next();
            return last;
        };
        const auto mid = advance(480);
        require(near(mid.fixedPan, 0.5f) && near(mid.voicePan, -0.5f), "Rampa di posizione a 10 ms");
        require(near(mid.spatial, 0.5f) && near(mid.orbit, 0.5f) && near(mid.vertical, 0.5f)
                && mid.ambisonic == 0 && std::abs(mid.azimuthDeg) < 0.001f
                && std::abs(mid.elevationDeg - 40) < 0.001f, "Rampa spaziale");
        require(near(mid.phaseOffset, 0.375f) && near(mid.humanize, 0.25f)
                && near(mid.lowMotion, 0.35f) && near(mid.highMotion, 0.65f)
                && near(mid.monoCheck, 0.5f) && near(mid.curve[2], 0)
                && mid.oneShot && mid.trigger && mid.shape == p::Wave::draw, "Controlli LFO e mono");
        require(near(mid.width, 1.5f) && near(mid.motion, 0.5f) && near(mid.rateHz, 0.5f)
                && near(mid.depth, 0.25f) && std::abs(mid.bassMonoHz - 220) < 0.02f
                && near(mid.transientPreserve, 0.5f) && near(mid.monoSafe, 0.5f)
                && near(mid.mix, 0.5f) && near(mid.gain, 0.625594f), "Rampa a 10 ms");
        require(near(mid.character[0], 0.5f) && mid.character[1] == 0 && near(mid.character[2], 0.5f),
                "Transizione Character");
        const auto end = advance(480);
        require(end.fixedPan == 1 && end.voicePan == -1, "Posizione a 20 ms");
        require(end.width == 2 && end.motion == 1 && end.depth == 0 && end.monoSafe == 0
                && end.mix == 0 && end.character[2] == 1, "Fine rampa a 20 ms");
        for (int division = 1; division <= 5; ++division)
        {
            change(plugin, p::rateSync, float(division));
            ramp.updateTargets(120);
            require(near(advance(960).rateHz, float(1 << (division - 1)) * 0.5f), "Rate Sync");
        }
        ramp.updateTargets(60);
        require(near(advance(480).rateHz, 6), "Cambio BPM discontinuo");
        for (double bpm : { 0.0, -1.0, std::numeric_limits<double>::quiet_NaN() })
        {
            ramp.updateTargets(bpm);
            require(near(advance(960).rateHz, 0.75f), "Rate libero senza tempo valido");
        }
        change(plugin, p::rateSync, 0);
        change(plugin, p::width, 0);
        ramp.updateTargets(120);
        const auto interrupted = advance(240);
        require(near(interrupted.width, 1.5f) && near(interrupted.rateHz, 0.75f), "Rate Free");
        change(plugin, p::width, 200);
        ramp.updateTargets(120);
        require(near(advance(480).width, 1.75f), "Salto al cambio di bersaglio durante la rampa");
    }

    void rearCrossing()
    {
        for (bool original : { true, false })
        {
            ParallaxProcessor instance;
            change(instance, p::sceneOn, 1);
            change(instance, p::mainAz, 179);
            change(instance, p::rotationMode, original ? 0 : 1);
            instance.setRateAndBufferSizeDetails(48000, 32);
            instance.prepareToPlay(48000, 32);
            instance.meters().start();
            juce::AudioBuffer<float> block(2, 32);
            block.clear();
            juce::MidiBuffer midi;
            instance.processBlock(block, midi);
            change(instance, p::mainAz, -179);
            float maxLateral = 0;
            for (int i = 0; i < 450; ++i)
            {
                instance.processBlock(block, midi);
                maxLateral = std::max(maxLateral, std::abs(instance.meters().scenePosition[1].load()));
            }
            require(instance.meters().scenePosition[1].load() < -0.015f, "Azimut finale errato");
            require(original ? maxLateral > 0.4f : maxLateral < 0.02f, "Passaggio posteriore originale o breve");
            instance.meters().stop();
        }
    }

    void multiAutomation()
    {
        ParallaxProcessor instance;
        instance.setRateAndBufferSizeDetails(48000, 128);
        change(instance, p::multiCount, 8);
        change(instance, p::multiMode, 8);
        instance.prepareToPlay(48000, 128);
        instance.meters().start();
        juce::AudioBuffer<float> block(2, 128);
        juce::MidiBuffer midi;
        float previous = 0;
        for (int n = 0; n < 800; ++n)
        {
            if (n == 180) change(instance, p::multiCount, 2);
            if (n == 240) change(instance, p::multiCount, 8);
            if (n == 310) change(instance, p::multiMode, 1);
            if (n == 390) change(instance, p::multiMode, 6);
            if (n == 500) change(instance, p::multiSync, 0);
            if (n == 560) change(instance, p::objectEngine, 1);
            if (n == 620) change(instance, p::multiMode, 0);
            for (int i = 0; i < 128; ++i)
                for (int ch = 0; ch < 2; ++ch)
                    block.setSample(ch, i, 0.1f * std::sin((128*n+i) * 0.038f));
            instance.processBlock(block, midi);
            instance.meters().drain([](const auto&) {});
            for (int i = 0; i < 128; ++i)
            {
                const float y = block.getSample(0, i);
                require(std::abs(y-previous) < 0.018f, "Discontinuità durante cambio delle copie");
                previous = y;
            }
            if (n == 170 || n == 230 || n == 300 || n == 380 || n == 550 || n == 799)
            {
                const bool eight = n == 170 || n == 300 || n == 550;
                const auto& xyz = instance.meters().scenePosition;
                const float h = std::abs(xyz[24].load()) + std::abs(xyz[25].load()) + std::abs(xyz[26].load());
                require(eight ? h > 0.8f : h == 0, "Copia H non aggiornata");
                if (n == 799) require(xyz[4].load() > 0.8f && xyz[7].load() < -0.7f, "Ripristino copie A e B");
            }
        }
        instance.meters().stop();
    }

    void audioRamp(double sampleRate, bool opposite)
    {
        ParallaxProcessor plugin;
        plugin.setRateAndBufferSizeDetails(sampleRate, 512);
        plugin.prepareToPlay(sampleRate, 512);
        change(plugin, p::outputGain, -12);
        change(plugin, p::mix, 0);
        int processed = 0;
        juce::MidiBuffer midi;
        for (int size : { 0, 1, 127, 32, 512, 512, 512, 512 })
        {
            juce::AudioBuffer<float> buffer(2, size);
            for (int i = 0; i < size; ++i)
            {
                buffer.setSample(0, i, 0.5f);
                buffer.setSample(1, i, opposite ? -0.5f : 0.5f);
            }
            plugin.processBlock(buffer, midi);
            for (int i = 0; i < size; ++i)
            {
                const auto t = float(std::min(1.0, ++processed / (0.020 * sampleRate)));
                const auto expected = 0.5f * (1.0f + t * (std::pow(10.0f, -0.6f) - 1.0f));
                const auto l = buffer.getSample(0, i), r = buffer.getSample(1, i);
                if (opposite)
                    require(near(l, expected) && near(r, -expected), "Segnale in opposizione alterato");
                else
                {
                    require(near(0.5f * (l + r), expected), "Rampa di guadagno alterata durante il cambio di Mix");
                    if (t == 1.0f)
                        require(l == r, "Coda con Mix a zero");
                }
            }
        }
        plugin.releaseResources();
    }
}

int main()
{
    try
    {
        juce::ScopedJuceInitialiser_GUI gui;
        parametersAndEditor();
        stateRoundTrip();
        smoothingAndTempo();
        rearCrossing();
        multiAutomation();
        for (double rate : { 44100.0, 48000.0, 96000.0 })
        {
            audioRamp(rate, false);
            audioRamp(rate, true);
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
