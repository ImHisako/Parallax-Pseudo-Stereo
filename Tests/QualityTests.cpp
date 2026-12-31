#include "Source/PluginProcessor.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace
{
    namespace p = parallax;
    using Pair = std::array<float, 2>;
    using Audio = std::vector<Pair>;

    void require(bool ok, const char* message)
    {
        if (! ok) throw std::runtime_error(message);
    }

    // Ordine host indipendente dalla tabella usata dal processore.
    constexpr std::string_view ids[] {
        "width", "motion", "rate", "depth", "character", "bassMono", "transientPreserve",
        "monoSafe", "mix", "outputGain", "rateSync", "shape", "phaseOffset", "humanize",
        "oneShot", "trigger", "lowMotion", "highMotion", "monoCheck", "curve0", "curve1",
        "curve2", "curve3", "curve4", "curve5", "curve6", "curve7", "autoMode",
        "referenceMatch", "referenceDb", "fullAutoPan", "panDepth", "panReverse",
        "spatialMode", "azimuth", "elevation", "neuralStereo", "artifactGuard", "liveMode",
        "referenceTilt", "lfeSend", "fixedPan", "voicePan",
        "sceneOn", "objectEngine", "voiceMotion", "smartGuard", "scenePath", "sceneRate",
        "sceneSize", "sceneFocus", "doppler", "levelDrive", "pitchDrive", "toneDrive",
        "pulseDrive", "mainAz", "mainEl", "mainDist", "objAAz", "objAEl",
        "objADist", "objALevel", "objADelay", "objAPitch", "objASpeed", "objBAz",
        "objBEl", "objBDist", "objBLevel", "objBDelay", "objBPitch", "objBSpeed",
        "objCAz", "objCEl", "objCDist", "objCLevel", "objCDelay", "objCPitch",
        "objCSpeed", "rotationMode", "rotationAccel", "rotationDirection", "rotationTurns", "rotationRestart",
        "multiMode", "multiCount", "multiSync", "multiAuto",
        "objDAz", "objDEl", "objDDist", "objDLevel", "objDDelay", "objDPitch", "objDSpeed",
        "objEAz", "objEEl", "objEDist", "objELevel", "objEDelay", "objEPitch", "objESpeed",
        "objFAz", "objFEl", "objFDist", "objFLevel", "objFDelay", "objFPitch", "objFSpeed",
        "objGAz", "objGEl", "objGDist", "objGLevel", "objGDelay", "objGPitch", "objGSpeed",
        "objHAz", "objHEl", "objHDist", "objHLevel", "objHDelay", "objHPitch", "objHSpeed",
        "objATilt", "objAPath", "objBTilt", "objBPath", "objCTilt", "objCPath", "objDTilt", "objDPath",
        "objETilt", "objEPath", "objFTilt", "objFPath", "objGTilt", "objGPath", "objHTilt", "objHPath"
    };
    static_assert(std::size(ids) == p::count);

    void configure(ParallaxProcessor& plugin, int channels, int rate, int block)
    {
        auto layout = plugin.getBusesLayout();
        layout.inputBuses.set(0, juce::AudioChannelSet::canonicalChannelSet(channels));
        require(plugin.setBusesLayout(layout), "Layout QA rifiutato");
        plugin.setRateAndBufferSizeDetails(rate, block);
        plugin.prepareToPlay(rate, block);
        require(plugin.getLatencySamples() == 0 && plugin.getNumPrograms() == 8,
                "Latenza o numero programmi cambiato");
    }

    void validate(float x)
    {
        std::uint32_t bits = 0;
        static_assert(sizeof(bits) == sizeof(x));
        std::memcpy(&bits, &x, sizeof(x));
        require((bits & 0x7fffffffu) == 0 || (bits & 0x7f800000u) != 0,
                "Campione subnormale in uscita");
        require(std::isfinite(x) && std::abs(x) <= 1, "Campione fuori scala o non finito");
    }

    void hostContract()
    {
        ParallaxProcessor plugin, reopened;
        configure(plugin, 2, 48000, 128);
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> block(2, 128);
        for (int i = 0; i < p::count; ++i)
        {
            const auto& d = p::definitions[size_t(i)];
            auto* control = plugin.parameters.getParameter(d.id);
            require(ids[i] == d.id && control && control->getParameterIndex() == i
                    && control->isAutomatable(), d.id);
            control->beginChangeGesture();
            for (float value : { 1.0f, 0.0f, 0.75f, 0.25f, 1.0f })
            {
                control->setValueNotifyingHost(value);
                const auto real = plugin.parameters.getRawParameterValue(d.id)->load();
                require(std::abs(real - control->convertFrom0to1(value)) < 0.0005f, d.id);
                for (int j = 0; j < block.getNumSamples(); ++j)
                {
                    block.setSample(0, j, 0.1f * std::sin(0.13f * j));
                    block.setSample(1, j, 0.1f * std::cos(0.09f * j));
                }
                plugin.processBlock(block, midi);
                for (int j = 0; j < block.getNumSamples(); ++j)
                    for (int ch = 0; ch < 2; ++ch)
                        validate(block.getSample(ch, j));
            }
            control->endChangeGesture();
        }

        juce::MemoryBlock state;
        plugin.getStateInformation(state);
        const auto xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
        require(xml && xml->hasTagName("ParallaxState") && xml->getIntAttribute("version") == 10,
                "Schema dello stato cambiato");
        reopened.setStateInformation(state.getData(), int(state.getSize()));
        const auto patch = reopened.bank.capture();
        for (size_t i = 0; i < patch.size(); ++i)
            require(std::abs(patch[i] - p::definitions[i].high) < 0.0005f, p::definitions[i].id);
    }

    enum class Input { mono, dualMono, stereo };

    Audio render(ParallaxProcessor& plugin, Input source, bool variable)
    {
        constexpr int sizes[] { 0, 1, 7, 63, 512, 32, 127, 2049, 3, 256 };
        constexpr int count = 12289;
        Audio result;
        result.reserve(count);
        juce::MidiBuffer midi;
        double side = 0;
        int block = 0;
        for (int start = 0; start < count; ++block)
        {
            const int n = std::min(count - start, variable ? sizes[block % std::size(sizes)] : 128);
            juce::AudioBuffer<float> buffer(2, n);
            for (int i = 0; i < n; ++i)
            {
                const auto x = 0.13f * std::cos(0.13f * (start + i));
                const auto y = source == Input::stereo ? 0.07f * std::sin(0.21f * (start + i)) : x;
                buffer.setSample(0, i, x);
                // Il canale di sola uscita in 1→2 può contenere dati arbitrari.
                buffer.setSample(1, i, source == Input::mono ? -0.75f : y);
                result.push_back({ x, y });
            }
            plugin.processBlock(buffer, midi);
            for (int i = 0; i < n; ++i)
            {
                auto& dry = result[size_t(start + i)];
                const auto l = buffer.getSample(0, i), r = buffer.getSample(1, i);
                validate(l);
                validate(r);
                require(std::abs(l + r - dry[0] - dry[1]) < 2.e-6f, "Mid o latenza variati");
                side += std::abs(l - dry[0]);
                dry = { l, r };
            }
            start += n;
        }
        require(side > 0.1, "Il percorso elaborato non e' attivo");
        return result;
    }

    void layoutAndTransport()
    {
        ParallaxProcessor plugin;
        plugin.setCurrentProgram(4);
        for (int rate : { 44100, 48000, 88200, 96000, 176400, 192000, 48000, 44100 })
        {
            configure(plugin, 1, rate, 128);
            const auto mono = render(plugin, Input::mono, false);
            plugin.releaseResources();
            configure(plugin, 2, rate, 32);
            require(mono == render(plugin, Input::dualMono, true), "Differenza mono/doppio mono");
            plugin.releaseResources();
            configure(plugin, 2, rate, 2049);
            const auto stereo = render(plugin, Input::stereo, false);
            require(stereo != mono && plugin.meterReading().valid, "Ingresso R ignorato o meter inattivo");
            plugin.reset();
            require(! plugin.meterReading().valid && std::isnan(plugin.inputRatio()),
                    "Misure precedenti al reset");
            require(stereo == render(plugin, Input::stereo, true), "Stato residuo dopo reset o cambio blocchi");
            plugin.releaseResources();
            require(plugin.getCurrentProgram() == 4, "Programma perso dopo riconfigurazione");
        }
    }

    void voicePosition()
    {
        for (int rate : { 44100, 48000, 96000 })
        for (int channels : { 1, 2 })
        {
            ParallaxProcessor plugin;
            auto patch = plugin.bank.capture();
            patch[p::fixedPan] = patch[p::fullAutoPan] = 1;
            patch[p::voicePan] = -100;
            patch[p::motion] = 100;
            patch[p::width] = 200;
            plugin.bank.apply(patch, false);
            configure(plugin, channels, rate, 128);
            juce::MidiBuffer midi;
            const int length = rate / 50;
            const float mid = channels == 1 ? 0.125f : 0.09375f;
            float previous = -1;
            for (int percent : { -100, 100, -35, 0, 60, -100, 100 })
            {
                patch[p::voicePan] = float(percent);
                patch[p::spatialMode] = percent == 100 ? 3 : 0;
                patch[p::mix] = percent == -35 || percent == 60 ? 0 : 100;
                plugin.bank.apply(patch, false);
                const float target = percent * 0.01f;
                int done = 0;
                for (int n : { 1, 31, 127, 256, 511, 1024, 2048 })
                {
                    juce::AudioBuffer<float> block(2, n);
                    std::fill_n(block.getWritePointer(0), n, 0.125f);
                    std::fill_n(block.getWritePointer(1), n, channels == 1 ? -0.75f : 0.0625f);
                    plugin.processBlock(block, midi);
                    for (int i = 0; i < n; ++i)
                    {
                        const float l = block.getSample(0, i), r = block.getSample(1, i);
                        const float t = float(std::min(++done, length)) / length;
                        const float pan = previous + t * (target - previous);
                        require(std::abs(l - mid * (1 - pan)) < 0.00001f
                                && std::abs(r - mid * (1 + pan)) < 0.00001f, "Traiettoria del pan manuale");
                        require(std::abs((l + r) * 0.5f - mid) < 1.e-6f, "Somma mono del pan manuale");
                        if (done >= length && std::abs(percent) == 100)
                            require((percent > 0 ? l : r) == 0, "Residuo sul lato escluso");
                    }
                }
                previous = target;
            }
            juce::AudioBuffer<float> block(2, 4096);
            const auto renderConstant = [&](float value, bool bypass = false)
            {
                for (int ch = 0; ch < 2; ++ch)
                    std::fill_n(block.getWritePointer(ch), block.getNumSamples(), value);
                if (bypass) plugin.processBlockBypassed(block, midi);
                else plugin.processBlock(block, midi);
            };
            patch[p::monoCheck] = 1;
            plugin.bank.apply(patch, false);
            renderConstant(0.25f);
            require(block.getSample(0, 4095) == 0.25f && block.getSample(1, 4095) == 0.25f, "Prova mono");
            patch[p::monoCheck] = 0;
            plugin.bank.apply(patch, false);
            renderConstant(1);
            require(block.getMagnitude(0, 4096) <= 1 && block.getSample(0, 4095) == 0
                    && block.getSample(1, 4095) == 1, "Limitatore in pan estremo");
            renderConstant(0);
            require(block.getMagnitude(0, 4096) == 0, "Coda inattesa in posizione fissa");
            renderConstant(0.25f, true);
            require(block.getSample(0, 4095) == 0.25f && block.getSample(1, 4095) == 0.25f, "Bypass del pan");
            patch[p::fixedPan] = 0;
            patch[p::spatialMode] = 0;
            patch[p::mix] = 0;
            plugin.bank.apply(patch, false);
            renderConstant(0.25f);
            require(block.getSample(0, 4095) == 0.25f && block.getSample(1, 4095) == 0.25f, "Uscita da posizione fissa");
        }
    }

    void calibration()
    {
        using Status = p::VoiceCalibration::Status;
        p::VoiceCalibration analyzer;
        for (int rate : {44100, 48000, 96000, 192000})
        {
            analyzer.prepare(rate);
            std::array<float, 511> x {};
            const auto collect = [&](float hz, float level)
            {
                analyzer.start();
                for (int n = 0; n < rate*4;)
                {
                    const int count = std::min(rate*4 - n, n % 2 ? 128 : 511);
                    for (int i = 0; i < count; ++i)
                        x[i] = hz == 0 ? level : level * std::sin(float(6.283185307 * (i+n) * hz / rate));
                    analyzer.process(x.data(), x.data(), count);
                    n += count;
                    if (n < rate*4) require(analyzer.status() == Status::listening, "Calibrazione anticipata");
                }
                return analyzer.status();
            };
            require(collect(0, 0) == Status::quiet && collect(0, 0.1f) == Status::quiet
                    && collect(200, 0.0001f) == Status::quiet, "Calibrazione con silenzio, DC o ingresso debole");
            require(collect(105, 0.1f) == Status::ready && analyzer.progress() == 1, "Analisi voce grave");
            const auto dark = analyzer.suggestion();
            require(collect(3000, 0.1f) == Status::ready, "Analisi brillante");
            const auto bright = analyzer.suggestion();
            require(dark.bass > bright.bass && dark.transient < bright.transient &&
                    dark.width != bright.width && dark.motion > bright.motion, "Suggerimenti non personalizzati");
            for (float v : { 1.f, -1.f, std::numeric_limits<float>::quiet_NaN() })
            {
                analyzer.start();
                analyzer.process(&v, &v, 1);
                require(analyzer.status() == Status::overload, "Ingresso saturo accettato");
            }
            analyzer.start();
            analyzer.process(x.data(), x.data(), 511);
            analyzer.cancel();
            analyzer.process(x.data(), x.data(), 511);
            require(analyzer.status() == Status::idle, "Analisi non annullata");
        }
    }

    void extremes()
    {
        ParallaxProcessor plugin;
        plugin.setCurrentProgram(4);
        configure(plugin, 2, 48000, 128);
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> buffer(2, 128);
        const auto tiny = std::numeric_limits<float>::denorm_min();
        const auto huge = std::numeric_limits<float>::max();
        const auto inf = std::numeric_limits<float>::infinity();
        const auto nan = std::numeric_limits<float>::quiet_NaN();

        const auto drive = [&](Pair dry, int blocks, bool bypass = false, bool silent = false)
        {
            for (int k = 0; k < blocks; ++k)
            {
                for (int ch = 0; ch < 2; ++ch)
                    std::fill_n(buffer.getWritePointer(ch), 128, dry[ch]);
                if (bypass) plugin.processBlockBypassed(buffer, midi);
                else plugin.processBlock(buffer, midi);
                for (int i = 0; i < 128; ++i)
                {
                    const auto l = buffer.getSample(0, i), r = buffer.getSample(1, i);
                    validate(l);
                    validate(r);
                    if (silent)
                        require(l == 0 && r == 0, "Silenzio contaminato");
                    if (std::abs(dry[0]) <= 1 && std::abs(dry[1]) <= 1)
                        require(std::abs(l + r - dry[0] - dry[1]) < 2.e-6f, "DC o somma mono alterata");
                }
            }
        };
        drive({ 0, 0 }, 64, false, true);
        drive({ tiny, -tiny }, 64, false, true);
        drive({ inf, nan }, 16, false, true);
        drive({ -inf, tiny }, 16, true, true);
        drive({ tiny, -tiny }, 16, true, true);
        drive({ 1, 1 }, 128);
        drive({ -1, -1 }, 128);
        drive({ 1, -1 }, 128);
        drive({ 0.25f, -0.125f }, 375);
        drive({ 0, 0 }, 750);
        require(buffer.getMagnitude(0, 128) < 1.e-12f, "Coda persistente dopo due secondi");
        drive({ huge, huge }, 16);
        drive({ huge, -huge }, 16);
        drive({ 0, 0 }, 750);
        drive({ 0.1f, 0.1f }, 16);
        require(render(plugin, Input::dualMono, true).size() == 12289, "Ripresa dopo sovraccarico");
        plugin.reset();
        drive({ 0, 0 }, 64, false, true);
    }
}

int main()
{
    try
    {
        juce::ScopedJuceInitialiser_GUI gui;
        hostContract();
        layoutAndTransport();
        voicePosition();
        calibration();
        extremes();
        std::cout << "QA_OK parameters=" << p::count << " rates=6 layouts=3 reset=ok extremes=ok denormals=ok\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
