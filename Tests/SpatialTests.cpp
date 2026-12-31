#include "Source/PluginProcessor.h"
#include <complex>
#include <iostream>
#include <stdexcept>

namespace
{
    namespace p = parallax;
    using Layout = juce::AudioChannelSet;
    constexpr double tau = 6.283185307179586;

    void require(bool ok, const char* message)
    {
        if (! ok) throw std::runtime_error(message);
    }

    bool near(float a, float b) { return std::abs(a - b) < 1.e-5f; }

    void compareTrajectory(int rate)
    {
        p::Trajectory path;
        path.prepare(rate);
        p::Controls c;
        c.orbit = c.vertical = 1;
        c.depth = 1;
        for (int i = 0; i < rate; ++i)
        {
            if (i == 200) c.panReverse = 1;
            if (i == rate / 4) c.rateHz = 40;
            if (i == rate / 3) c.azimuthDeg = -175;
            if (i == rate / 2) c.elevationDeg = 32;
            if (i == rate * 3 / 4) c.orbit = c.vertical = 0.6f;
            const auto expected = p::Trajectory::position(c, path.turns());
            const auto actual = path.next(c);
            require(near(expected.x, actual.x) && near(expected.y, actual.y) && near(expected.z, actual.z),
                    "Interpolazione della traiettoria o invalidazione dei coefficienti");
        }
    }

    void compareDecoder(int rate)
    {
        constexpr p::Direction axes[] { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 },
                                        { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
        p::AmbisonicDecoder decoder;
        decoder.prepare(rate);
        std::array<p::Hrtf, 6> reference;
        for (auto& h : reference) h.prepare(rate);
        for (int i = 0; i < 8192; ++i)
        {
            if (i == 2671)
            {
                decoder.reset();
                for (auto& h : reference) h.reset();
            }
            const float safe = (i % 201) * 0.005f;
            const p::Ambisonic a { std::sin(i * 0.11f), std::cos(i * 0.25f),
                                  std::sin(i * 0.47f), std::cos(i * 0.03f) };
            const float projection[] { a.x, -a.x, a.y, -a.y, a.z, -a.z };
            p::SpatialDelta expected;
            for (size_t j = 0; j < reference.size(); ++j)
            {
                const auto d = reference[j].process(a.w / 6 + 0.5f * projection[j], axes[j], safe);
                expected.mid += d.mid;
                expected.side += d.side;
            }
            const auto d = decoder.process(a, safe);
            require(near(d.mid, expected.mid) && near(d.side, expected.side), "Decodifica FOA diversa da sei HRTF");
        }
    }

    void setup(ParallaxProcessor& instance, Layout in, Layout out, int rate)
    {
        auto layout = instance.getBusesLayout();
        layout.inputBuses.set(0, in);
        layout.outputBuses.set(0, out);
        require(instance.setBusesLayout(layout), "Bus rifiutato");
        instance.setRateAndBufferSizeDetails(rate, 128);
        instance.prepareToPlay(rate, 128);
        require(instance.getLatencySamples() == 0, "Latenza segnalata");
    }

    void paths(int rate)
    {
        p::Hrtf h;
        h.prepare(rate);
        int firstFar = -1;
        for (int i = 0; i < rate / 500; ++i)
        {
            const float impulse = i == 0 ? 1.0f : 0.0f;
            const auto response = h.process(impulse, { 0, 1, 0 }, 0);
            if (i == 0) require(impulse + response.mid + response.side > 0.8f, "Orecchio vicino in ritardo");
            if (firstFar < 0 && std::abs(impulse + response.mid - response.side) > 1.e-5f)
                firstFar = i;
        }
        require(std::abs(firstFar - 0.00065 * rate) <= 1, "Ritardo interaurale errato");

        p::Controls c;
        c.azimuthDeg = 0;
        c.orbit = c.vertical = 1;
        c.rateHz = 1;
        p::Trajectory path;
        path.prepare(rate);
        for (int n = 0; n <= rate; ++n)
        {
            const auto d = path.next(c);
            require(near(d.x * d.x + d.y * d.y + d.z * d.z, 1), "Direzione non unitaria");
            if (n == rate / 8) require(d.z > 0.64f, "8D senza elevazione");
            if (n == rate / 4) require(near(d.y, 1), "Rotazione 8D");
            if (n == rate / 2) require(near(d.x, -1), "Semigiro");
            if (n == rate) require(near(d.x, 1), "Orbita aperta");
        }
        path.reset();
        c.panReverse = 1;
        c.vertical = 0;
        for (int n = 0; n <= rate / 4; ++n)
        {
            const auto d = path.next(c);
            require(near(d.z, 0), "Quota 4D instabile");
            if (n == rate / 4) require(near(d.y, -1), "Reverse");
        }
    }

    void buses(int rate)
    {
        ParallaxProcessor encoder, decoder;
        auto patch = encoder.bank.capture();
        patch[p::fixedPan] = 1;
        patch[p::voicePan] = 100;
        decoder.bank.apply(patch, false);
        patch[p::azimuth] = 90;
        patch[p::elevation] = 30;
        encoder.bank.apply(patch, false);
        auto invalid = encoder.getBusesLayout();
        invalid.outputBuses.set(0, Layout::quadraphonic());
        require(! encoder.checkBusesLayoutSupported(invalid), "Quad confuso con FOA");
        invalid.outputBuses.set(0, Layout::ambisonic(2));
        require(! encoder.checkBusesLayoutSupported(invalid), "Ordine non supportato");
        for (int channels : { 1, 2 })
        {
            setup(encoder, Layout::canonicalChannelSet(channels), Layout::ambisonic(1), rate);
            setup(decoder, Layout::ambisonic(1), Layout::stereo(), rate);
            juce::AudioBuffer<float> audio(4, 1024);
            juce::MidiBuffer midi;
            audio.clear();
            audio.setSample(0, 0, channels == 1 ? 0.2f : 0.3f);
            audio.setSample(1, 0, channels == 1 ? -0.5f : 0.1f);
            audio.setSample(3, 10, 0.8f);
            encoder.processBlock(audio, midi);
            require(near(audio.getSample(0, 0), 0.2f) && near(audio.getSample(1, 0), 0.17320508f)
                    && near(audio.getSample(2, 0), 0.1f) && near(audio.getSample(3, 0), 0)
                    && audio.getSample(3, 10) == 0, "Ordine ACN o normalizzazione SN3D");
            decoder.processBlock(audio, midi);
            require(audio.getSample(0, 0) > audio.getSample(1, 0) && audio.getSample(1, 0) > 0,
                    "Decodifica FOA, ritardo o lato errato");
            for (int axis = 0; axis < 4; ++axis)
            {
                decoder.reset();
                audio.clear();
                audio.setSample(axis, 0, 0.1f);
                decoder.processBlock(audio, midi);
                require(audio.getMagnitude(0, 1024) > 1.e-5f, "Componente FOA ignorata");
            }
            audio.clear();
            audio.setSample(1, 0, std::numeric_limits<float>::quiet_NaN());
            audio.setSample(2, 0, std::numeric_limits<float>::infinity());
            audio.setSample(3, 0, std::numeric_limits<float>::max());
            decoder.processBlock(audio, midi);
            for (int i = 0; i < 1024; ++i)
                for (int ch = 0; ch < 2; ++ch)
                    require(std::abs(audio.getSample(ch, i)) <= 1, "FOA non finito o saturato");
            for (int i = 0; i < 4; ++i)
            {
                for (int ch = 0; ch < 4; ++ch) std::fill_n(audio.getWritePointer(ch), 1024, 0.2f);
                encoder.processBlockBypassed(audio, midi);
                if (i == 3)
                    require(near(audio.getSample(0, 0), 0.2f) && audio.getMagnitude(1, 0, 1024) == 0,
                            "Bypass encoder");
                decoder.processBlockBypassed(audio, midi);
            }
            require(near(audio.getSample(0, 1023), 0.2f) && near(audio.getSample(1, 1023), 0.2f),
                    "Bypass decoder");
        }
    }

    void stereo(int mode, int rate)
    {
        ParallaxProcessor plugin;
        auto patch = plugin.bank.capture();
        patch[p::spatialMode] = float(mode);
        patch[p::azimuth] = 70;
        patch[p::rate] = 1;
        patch[p::fullAutoPan] = 1; // La scelta spaziale prevale anche in Parallax Mic.
        plugin.bank.apply(patch, false);
        setup(plugin, Layout::mono(), Layout::stereo(), rate);
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> impulse(2, 128);
        impulse.clear();
        impulse.setSample(0, 0, 0.1f);
        plugin.processBlock(impulse, midi);
        require(impulse.getSample(0, 0) > 0.1f && impulse.getSample(1, 0) > 0, "Impulso spaziale");
        plugin.reset();
        impulse.clear();
        plugin.processBlock(impulse, midi);
        require(impulse.getMagnitude(0, 128) == 0, "Coda dopo reset");

        for (int hz : { 60, 3500 })
        {
            plugin.reset();
            double mid = 0, side = 0, dry = 0;
            double first = 0, second = 0;
            int n = 0;
            for (int k = 0; n < rate; ++k)
            {
                constexpr int sizes[] { 0, 1, 511, 64, 129, 32 };
                const int frames = std::min(rate - n, sizes[k % 6]);
                juce::AudioBuffer<float> audio(2, frames);
                audio.clear();
                auto input = [&](int i) { return float(0.1 * std::sin(tau * hz * i / rate)); };
                for (int i = 0; i < frames; ++i) audio.setSample(0, i, input(n + i));
                plugin.processBlock(audio, midi);
                for (int i = 0; i < frames; ++i, ++n)
                {
                    if (n < rate / 10) continue;
                    const float l = audio.getSample(0, i), r = audio.getSample(1, i);
                    mid += 0.25 * (l + r) * (l + r);
                    side += 0.25 * (l - r) * (l - r);
                    dry += input(n) * input(n);
                    if (n < rate / 5) first += l * l - r * r;
                    if (n > rate / 2 && n < 7 * rate / 10) second += l * l - r * r;
                }
            }
            require(std::abs(10 * std::log10(mid / dry)) <= 0.5, "Timbro mono fuori tolleranza");
            if (hz == 60) require(side / mid < 0.001, "Bass Mono sotto 30 dB");
            else
            {
                require(side / mid > 0.01 && first > 0, "Apertura o direzione iniziale");
                require((mode == 2 || mode == 3) ? second < 0 : second > 0, "Movimento inatteso");
            }
        }
    }

    // Il tono superiore mantiene aperta la sonda. Includere le bande laterali
    // dell'orbita: misurare soltanto la riga a 60 Hz nasconderebbe il moto.
    void mixedBass(int rate)
    {
        for (int mode = 0; mode < 5; ++mode)
        {
            p::PseudoStereo engine;
            engine.prepare(rate);
            p::Controls c;
            c.spatial = mode < 2;
            c.azimuthDeg = 70;
            c.orbit = mode == 1;
            c.rateHz = c.scene.speed = 1;
            c.scene.enabled = mode == 2 || mode == 3;
            if (mode == 4)
            {
                c.scene.multi = p::Ensemble::chaos;
                c.scene.voices = 8;
                for (int i = 0; i < p::maxCopies; ++i)
                    c.scene.copies[size_t(i)] = {0, 0, 1, 0.4f, float(13 * i), float(2 * i - 7)};
            }
            c.scene.path = 1;
            if (mode == 3) c.scene.rotation = p::Rotation::infinite;
            c.scene.acceleration = 4;
            using Bin = std::complex<double>;
            std::array<Bin, 21> step, oscillator, side {};
            for (size_t j = 0; j < step.size(); ++j)
            {
                step[j] = std::polar(1.0, tau * (50 + j) / rate);
                oscillator[j] = 1;
            }
            Bin mid {};
            for (int i = 0; i < 2 * rate; ++i)
            {
                const double t = tau * i / rate;
                const float x = float(0.1 * (std::sin(60*t) + std::sin(1000*t)));
                const auto y = engine.process({x,x}, c, false);
                if (i < rate) continue;
                mid += oscillator[10] * (0.5 * (y.left + y.right));
                for (size_t j = 0; j < side.size(); ++j)
                {
                    side[j] += oscillator[j] * (0.5 * (y.left - y.right));
                    oscillator[j] *= step[j];
                }
            }
            double power = 0;
            for (auto v : side) power += std::norm(v);
            require(std::abs(std::abs(mid) / rate - 0.05) < 0.0005, "Fondamentale mono alterata");
            require(power < 0.001 * std::norm(mid), "Bass Mono con segnale misto");
            std::cout << "MIXED_BASS rate=" << rate << " mode=" << mode
                      << " dB=" << 10 * std::log10(power / std::norm(mid)) << '\n';
        }
    }

    void directionAndProtection()
    {
        p::Controls c;
        c.spatial = 1;
        for (int mode : { 1, 4 })
        for (int hz : { 220, 350, 1200, 3500 })
        {
            p::PseudoStereo left, right;
            left.prepare(48000);
            right.prepare(48000);
            c.ambisonic = mode == 4 ? 1 : 0;
            double balance = 0;
            for (int i = 0; i < 24000; ++i)
            {
                const float v = float(0.1 * std::sin(tau * hz * i / 48000));
                c.azimuthDeg = 35;
                const auto a = left.process({ v, v }, c, false);
                c.azimuthDeg = -35;
                const auto b = right.process({ v, v }, c, false);
                require(near(a.left, b.right) && near(a.right, b.left), "Asimmetria HRTF");
                if (i > 4800) balance += a.left * a.left - a.right * a.right;
            }
            require(balance > 0.1, "Inversione della direzione nei medio-bassi");
        }
        p::PseudoStereo engine;
        engine.prepare(48000);
        c.ambisonic = 0;
        c.mix = 0;
        const auto dry = engine.process({ 0.25f, -0.5f }, c, false);
        require(dry.left == 0.25f && dry.right == -0.5f, "Mix zero altera lo stereo");
        c.mix = 1;
        c.width = 2;
        c.orbit = c.vertical = 1;
        for (int i = 0; i < 20000; ++i)
        {
            const float value = i < 10000 ? 1.0f : -1.0f;
            const auto v = engine.process({ value, value }, c, false);
            require(std::abs(v.left) <= 1 && std::abs(v.right) <= 1, "Sovraccarico 8D");
        }
        for (int i = 0; i < 1024; ++i)
        {
            const auto v = engine.process({ 0.1f, 0.2f }, c, true);
            if (i > 500) require(v.left == 0.1f && v.right == 0.2f, "Bypass 8D");
        }
        for (int i = 0; i < 1024; ++i)
        {
            const auto v = engine.process({}, c, false);
            require(v.left == 0 && v.right == 0, "Storia HRTF dopo il bypass");
        }
    }
}

int main()
{
    try
    {
        juce::ScopedJuceInitialiser_GUI gui;
        directionAndProtection();
        for (int rate : { 44100, 48000, 96000, 192000 })
        {
            paths(rate);
            mixedBass(rate);
            compareTrajectory(rate);
            compareDecoder(rate);
            buses(rate);
            for (int mode = 1; mode <= 4; ++mode) stereo(mode, rate);
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
