#include "Source/PluginProcessor.h"
#include "GUI/PluginEditor.h"
#include <iostream>
#include <stdexcept>

namespace
{
    namespace p = parallax;
    using Set = juce::AudioChannelSet;

    void require(bool ok, const char* message)
    {
        if (! ok) throw std::runtime_error(message);
    }

    void stereo()
    {
        const auto steady = p::ParametricStereo::infer({ 0.6f, 0, 0, 0, 0, 0 });
        const auto transient = p::ParametricStereo::infer({ 0.6f, 1, 1, 0, 0, 0 });
        const auto wide = p::ParametricStereo::infer({ 0.6f, 0, 0, 1, 1, 0 });
        for (size_t i = 0; i < 2; ++i)
            require(steady[i] > 0.60f && transient[i] < steady[i] && wide[i] < steady[i], "Inferenza MLP");

        const auto measure = [](p::Controls c, bool impulse)
        {
            p::PseudoStereo engine;
            engine.prepare(48000);
            double energy = 0;
            for (int i = 0; i < 24000; ++i)
            {
                float x = impulse ? (i == 8192 ? 0.6f : 0.0f)
                                  : 0.12f * std::sin(i * 0.07f) + 0.06f * std::sin(i * 0.7f);
                const auto y = engine.process({x, x}, c, false);
                require(std::isfinite(y.left) && std::isfinite(y.right)
                        && std::abs(y.left + y.right - 2*x) < 2.e-6f, "Somma mono o latenza");
                if (i > 8192) energy += (y.left - y.right) * (y.left - y.right);
            }
            if (c.liveMode == 1) require(engine.getAnalysis().spectrum().transforms == 0, "FFT in Live");
            return energy;
        };

        p::Controls c;
        const double normal = measure(c, false);
        const double tail = measure(c, true);
        c.artifactGuard = 1;
        const double protectedTail = measure(c, true);
        require(tail > 0 && protectedTail < tail * 0.6, "Coda residua del transiente");
        c.artifactGuard = 0;
        c.neuralStereo = 1;
        const double neural = measure(c, false);
        require(neural > 0.001 && neural < normal * 0.98, "Modello scollegato dal Side");
        c.neuralStereo = 0;
        c.autoMode = 1;
        require(measure(c, false) < normal, "Analisi adattiva inattiva");
        c.liveMode = c.artifactGuard = c.neuralStereo = 1;
        require(measure(c, false) > 0.001, "Live senza decorrelazione");
        std::cout << "NEURAL_OK side_ratio=" << neural / normal << " tail_ratio=" << protectedTail / tail << '\n';
    }

    // Confronto in-place tra il percorso per blocchi e quello per campione.
    // Si entra ed esce dal ramo specializzato anche a metà di una traiettoria.
    void sceneBlocks()
    {
        p::PseudoStereo reference, engine;
        p::Controls c;
        auto& s = c.scene;
        s.reactive = s.objects = s.guard = 1;
        s.copies = {{ {65,-12,1.3f,0.34f,19,-3}, {-62,23,1.5f,0.30f,32,4}, {142,10,2.4f,0.23f,175,0,0.13f} }};
        for (int i = 3; i < p::maxCopies; ++i)
            s.copies[size_t(i)] = { -30, -5, 1, 0.4f, float(12*i), float(5-i), -0.5f };
        s.voices = 8;
        std::array<float, 511> l {}, r {};
        std::array<p::Stereo, 511> expected {};
        for (const int fs : {44100, 48000, 96000, 192000})
        {
            reference.prepare(fs);
            engine.prepare(fs);
            for (int n = 0; n < 320; ++n)
            {
                constexpr int sizes[] {1, 31, 32, 127, 128, 511};
                const int frames = sizes[n % 6];
                const bool mono = n % 3 == 0, bypass = n >= 267 && n < 290;
                s.path = (n / 32) % 6;
                s.rotation = p::Rotation((n / 37) % 7);
                s.multi = p::Ensemble((n / 33) % 9);
                s.sync = n % 51 < 36;
                s.clockwise = (n / 59) % 2;
                s.enabled = n >= 200;
                s.reactive = n >= 235 && n < 250 ? 0 : 1;
                s.guard = n >= 255 && n < 260 ? 0.4f : 1;
                if (n == 135) s.copies[0].az = -24;
                if (n == 160) s.copies[1].distance = 4;
                if (n == 180) s.copies[2].semitones = 7;
                if (n == 208) s.doppler = 0.8f;
                c.fixedPan = n >= 213 && n < 218 ? 1 : 0;
                c.monoCheck = n >= 220 && n < 225 ? 1 : 0;
                for (int i = 0; i < frames; ++i)
                {
                    l[i] = 0.1f * std::sin(i * 0.22f + n);
                    r[i] = 0.1f * std::cos(i * 0.4f - n);
                    expected[i] = reference.process({l[i], mono ? l[i] : r[i]}, c, bypass);
                }
                engine.processBlock(l.data(), r.data(), mono ? l.data() : r.data(), frames, c, bypass);
                for (int i = 0; i < frames; ++i)
                    require(std::abs(l[i] - expected[i].left) < 1.e-6f
                            && std::abs(r[i] - expected[i].right) < 1.e-6f, "Scena per blocchi diversa dal riferimento");
            }
        }
    }

    // Con l'anello pieno il percorso a controlli costanti può riusare i
    // ritardi. Il riferimento per campione ricalcola ogni lettura.
    void steadyCopies()
    {
        p::PseudoStereo reference, engine;
        p::Controls c;
        auto& s = c.scene;
        s.multi = p::Ensemble::chaos;
        s.voices = 8;
        s.enabled = s.objects = s.reactive = s.guard = 1;
        s.path = 3;
        for (int j = 0; j < 8; ++j)
            s.copies[size_t(j)] = {0, 0, 1, 0.4f, float(j * 13), j % 3 == 0 ? float(j-3) : 0};
        for (int fs : {44100, 48000, 96000, 192000})
        {
            engine.prepare(fs);
            reference.prepare(fs);
            std::array<float, 257> left {}, right {};
            std::array<p::Stereo, 257> expected {};
            int position = 0;
            for (int n = 0; n < 800; ++n)
            {
                if (n == 610) s.copies[6].semitones = 0;
                if (n == 620) s.copies[4].level = 0;
                if (n == 630) s.copies[4].level = 0.4f;
                if (n == 640) s.copies[7].delayMs = 400;
                if (n == 660) s.copies[1].semitones = -12;
                if (n == 690) c.monoSafe = 0;
                if (n == 700) s.voices = 4;
                if (n == 720) s.voices = 8;
                if (n == 750) s.multi = p::Ensemble::off;
                if (n == 770) s.multi = p::Ensemble::chaos;
                const int frames = n % 5 == 0 ? 127 : 257;
                for (int i = 0; i < frames; ++i)
                {
                    left[i] = 0.12f * std::sin(float(position++) * 0.07f);
                    expected[i] = reference.process({left[i], left[i]}, c, false);
                }
                engine.processBlock(left.data(), right.data(), left.data(), frames, c, false);
                for (int i = 0; i < frames; ++i)
                    require(std::abs(left[i] - expected[i].left) < 1.e-6f
                            && std::abs(right[i] - expected[i].right) < 1.e-6f, "Ritardo o trasposizione Multi-Voice");
            }
            s.copies[1].semitones = 0;
            s.copies[6].semitones = 3;
            s.copies[7].delayMs = 91;
            c.monoSafe = 1;
        }
    }

    void multiVoice()
    {
        using Mode = p::Ensemble;
        p::Controls c;
        auto& s = c.scene;
        s.speed = 1;
        s.acceleration = 12;
        s.voices = 8;
        p::MultiVoice movement;
        const auto point = [&](int i) { return movement.position(c, i); };
        const auto direction = [&](int i) { return point(i).direction; };
        const auto dot = [](p::Direction a, p::Direction b) { return a.x*b.x + a.y*b.y + a.z*b.z; };
        const auto forward = [&](float t) { movement.advance(s, t); };
        s.multi = Mode::dual;
        const auto a = direction(0), b = direction(1);
        forward(0.125f);
        require(s.copyCount() == 2 && direction(0).x < a.x && direction(1).x < b.x
                && dot(direction(0),direction(1)) > -0.001f, "Double Orbit senza contro-rotazione");
        s.multi = Mode::quad;
        require(s.copyCount() == 4 && std::abs(dot(direction(0), direction(1))) < 0.0001f
                && dot(direction(1), direction(3)) < -0.999f, "Quad Orbit non equidistante");
        s.multi = Mode::cross;
        forward(0.25f);
        require(std::abs(direction(0).z) < 0.001f && direction(1).z > 0.999f, "Piani Cross Orbit");
        s.multi = Mode::blackHole;
        movement.reset();
        const float initial = point(0).distance;
        forward(1);
        const float closer = point(0).distance;
        forward(2);
        require(initial > closer && closer > point(0).distance && point(0).distance < 0.301f, "Black Hole");
        forward(1);
        require(std::abs(initial - point(0).distance) < 0.001f, "Rientro Black Hole");
        movement.reset();
        s.clockwise = true;
        forward(1);
        require(std::abs(closer - point(0).distance) < 0.001f, "Avvicinamento in senso orario");
        s.clockwise = false;
        movement.reset();
        s.multi = Mode::tornado;
        require(direction(7).z - direction(0).z > 1, "Altezze Tornado");
        s.multi = Mode::swarm;
        const auto first = direction(0), last = direction(7);
        forward(0.25f);
        require(std::abs(dot(first, direction(0)) - dot(last, direction(7))) > 0.02f,
                "Sciame senza movimento indipendente");
        s.multi = Mode::chaos;
        float minTurn = 0, maxTurn = 0;
        for (int i = 0; i < 400; ++i)
        {
            const auto before = direction(2);
            forward(0.02f);
            const auto after = direction(2);
            const float turn = before.x*after.y - before.y*after.x;
            minTurn = std::min(turn, minTurn);
            maxTurn = std::max(turn, maxTurn);
            require(dot(before, after) > 0.95f, "Salto in Chaos");
        }
        require(minTurn < -0.02f && maxTurn > 0.02f, "Chaos senza inversioni");
        s.multi = Mode::mirror;
        s.copies[0].tilt = 68;
        s.copies[0].path = p::CopyPath::eight;
        forward(0.13f);
        require(dot(direction(0), direction(1)) < -0.999f, "Specchio sul percorso personalizzato");
        s.multi = Mode::quad;
        s.sync = s.distribute = false;
        s.copies[0] = {};
        s.copies[1].spin = -1;
        movement.reset();
        forward(0.25f);
        require(direction(0).x > 0.999f && direction(1).y < -0.999f, "Orologi indipendenti");
        s.copies[0].path = p::CopyPath::draw;
        c.curve[0] = 0.75f;
        require(direction(0).y > 0.999f, "Disegno della copia A");
        s.sync = s.distribute = true;
        for (int i = 0; i < p::maxCopies; ++i)
            s.copies[size_t(i)] = {0, 0, 1.5f, 0.5f, float(4*i), float(i-3)};
        c.fullAutoPan = 1;
        for (int m = 1; m <= 8; ++m)
        {
            s.multi = Mode(m);
            p::PseudoStereo dsp;
            dsp.prepare(48000);
            double side = 0;
            for (int i = 0; i < 24000; ++i)
            {
                const float sample = i == 0 ? 1 : i < 2000 ? 0 : 0.16f * std::sin(i * 0.16f);
                const auto y = dsp.process({sample, sample}, c, false);
                require(std::abs(y.left) <= 1 && std::abs(y.right) <= 1
                        && std::abs(0.5f * (y.left+y.right) - sample) < 1.e-6f, "Multi-Voice picco, mono o latenza");
                side += std::abs(y.left-y.right);
            }
            require(side > 5, "Multi-Voice senza segnale laterale");
            for (int k = 1; k <= p::maxCopies; ++k)
            {
                const auto d = dsp.sceneDirection(size_t(k));
                require(k <= s.copyCount() ? dot(d,d) > 0.85f : dot(d,d) == 0, "Conteggio delle copie");
            }
        }
        s.multi = Mode::chaos;
        for (auto& v : s.copies) v.level = 0;
        s.copies[7] = { 0, 0, 1, 1, 25 };
        p::PseudoStereo isolated;
        isolated.prepare(48000);
        float peak = 0;
        c.transientPreserve = 0;
        for (int i = 0; i < 2500; ++i)
        {
            const float v = i == 0 ? 0.5f : 0;
            const auto y = isolated.process({v,v}, c, false);
            peak = std::max(peak, std::abs(y.left - y.right));
            if (i < 1199) require(peak == 0, "Copia H anticipata o voce principale decentrata");
        }
        require(peak > 0.001f, "Copia H assente");
    }

    void rotations()
    {
        using Mode = p::Rotation;
        p::SceneControls s;
        p::SceneRotation r;
        float previous = 0;
        const auto run = [&](int steps)
        {
            double travel = 0;
            for (int i = 0; i < steps; ++i)
            {
                const auto point = r.next(s, s.speed, 0.001);
                const double delta = std::remainder(double(point.az) - previous, 360.0);
                require(std::abs(delta) <= 0.361, "Salto nella rotazione");
                previous = point.az;
                travel += delta;
            }
            return travel / 360;
        };
        s.speed = 1;
        s.acceleration = 4;
        for (bool reverse : { false, true })
        {
            s.clockwise = reverse;
            const int sign = reverse ? -1 : 1;
            for (auto mode : { Mode::shortest, Mode::full, Mode::multi, Mode::infinite, Mode::boomerang, Mode::vortex })
            {
                s.rotation = mode;
                s.main.az = previous = 179;
                r.reset();
                const double first = run(100);
                if (mode == Mode::shortest)
                {
                    s.main.az = -179;
                    require(std::abs(run(1000)*360 - 2) < 0.001, "Percorso breve dietro la testa");
                    s.main.az = 1;
                    require(std::abs(run(1000)*sign - 0.5) < 0.0001, "Verso a 180 gradi");
                    continue;
                }
                require(std::abs(first * sign - 0.0202) < 0.0001, "Accelerazione iniziale");
                if (mode == Mode::full || mode == Mode::multi)
                {
                    const int turns = mode == Mode::full ? 1 : s.turns;
                    require(std::abs((first + run(4000))*sign - turns) < 0.0001, "Numero di giri");
                    require(std::abs(run(500)) < 0.0001, "Arresto dei giri");
                    s.main.az += sign * 45;
                    require(std::abs(run(4500)*sign - turns - 0.125) < 0.0001, "Raggiungimento bersaglio");
                    s.restart = ! s.restart;
                    require(std::abs(run(4500)*sign - turns) < 0.0001, "Riavvio giro");
                }
                else if (mode == Mode::boomerang)
                {
                    require((first + run(1150))*sign > 0.99 && run(1250)*sign < -0.99, "Ritorno Boomerang");
                }
                else
                {
                    run(300);
                    require(std::abs(run(3000)*sign - 3) < 0.0001, "Velocita orbita");
                    float near = 1, far = 1;
                    for (int i = 0; i < 1000; ++i)
                    {
                        const auto d = r.next(s, s.speed, 0.001).distance;
                        near = std::min(near, d);
                        far = std::max(far, d);
                    }
                    require(mode == Mode::vortex ? near < 0.36f && far > 1.64f : near == far, "Distanza Vortice");
                }
            }
        }
    }

    void voiceScene()
    {
        for (const int rate : {44100, 48000, 96000, 192000})
        {
            p::PseudoStereo dsp;
            dsp.prepare(rate);
            p::Controls c;
            auto& stage = c.scene;
            stage.enabled = 1;
            c.transientPreserve = 0;
            stage.size = 0;
            stage.main = {90, 0, 1};
            const auto first = dsp.process({0.1f, 0.1f}, c, false);
            require(first.left > first.right && std::abs(first.left + first.right - 0.2f) < 1.e-6f,
                    "Ritardo o orientamento iniziale 3D");
            stage.main.az = -90;
            dsp.reset();
            const auto mirror = dsp.process({0.1f, 0.1f}, c, false);
            require(std::abs(mirror.left - first.right) < 1.e-6f, "Simmetria scena");
            stage.main.az = 0;
            stage.reactive = 1;
            stage.pitchDrive = 1;
            stage.toneDrive = stage.levelDrive = 0;
            const auto tone = [&](float hz)
            {
                for (int i = 0; i < rate / 3; ++i)
                {
                    const float x = 0.14f * std::sin(i * (6.283185307f * hz / rate));
                    const auto y = dsp.process({x, x}, c, false);
                    require(std::abs(y.left + y.right - 2*x) < 1.e-6f, "Mid movimento vocale");
                }
                return dsp.sceneDirection(0).z;
            };
            dsp.reset();
            const float lower = tone(105);
            const float higher = tone(290);
            require(lower < -0.15f && higher > 0.35f, "Tono non collegato all'altezza");
            stage.reactive = 0;
            require(std::abs(tone(290)) < 0.001f, "Movimento vocale residuo");

            // Il solo interruttore Movimento vocale deve produrre audio
            // spaziale anche con Voce 3D e tutte le copie spente.
            stage.enabled = 0;
            stage.reactive = stage.toneDrive = 1;
            stage.pitchDrive = 0;
            dsp.reset();
            const auto response = [&](float hz)
            {
                double side = 0;
                for (int i = 0; i < rate/4; ++i)
                {
                    const float x = 0.1f * std::sin(i * (6.283185307f * hz / rate));
                    const auto y = dsp.process({x, x}, c, false);
                    if (i > rate/8) side += std::abs(y.left - y.right);
                }
                require(side > 0.1, "Movimento vocale senza uscita laterale");
                return dsp.sceneDirection(0).y;
            };
            const float dark = response(145);
            const float bright = response(5000);
            require(dark < -0.1f && bright > 0.1f, "Brillantezza non collegata al pan");
            stage.enabled = 1;
            stage.reactive = 0;
            tone(145);
            require(std::abs(dsp.sceneDirection(0).y) < 0.001f, "Pan vocale residuo");
            for (int k = 0; k < 3; ++k)
            {
                stage.objects = 1;
                stage.copies = {};
                stage.copies[size_t(k)] = {65, 20, 1, 0.8f, 40, 0, 0};
                dsp.reset();
                float energy = 0;
                for (int i = 0; i < rate / 12; ++i)
                {
                    const float x = i == 0 ? 0.25f : 0;
                    const auto y = dsp.process({x,x}, c, false);
                    if (i < rate * 0.04 - 1) require(y.left == y.right, "Copia in anticipo");
                    else energy += std::abs(y.left - y.right);
                }
                require(energy > 0.005f, "Copia muta");
            }
            stage.copies[0] = {-70, -5, 0.6f, 0.60f, 10, -5, -0.3f};
            stage.copies[1] = {35, 40, 1, 0.5f, 20, 7, 0.8f};
            stage.doppler = stage.reactive = stage.guard = 1;
            stage.size = 0.8f;
            for (int mode = 0; mode <= 5; ++mode)
            {
                stage.path = mode;
                double midPower = 0, power = 0;
                for (int i = 0; i < rate / 6; ++i)
                {
                    const float x = 0.08f * std::sin(i * 0.18f);
                    const auto y = dsp.process({x,x}, c, false);
                    const float mid = (y.left + y.right) * 0.5f;
                    midPower += mid * mid;
                    power += x * x;
                }
                require(std::abs(10 * std::log10(midPower/power)) < 0.5, "Tolleranza mono scena");
            }
            stage.objects = stage.enabled = stage.reactive = stage.guard = 0;
            dsp.reset();
            for (int i = 0; i < rate/4; ++i)
            {
                const auto y = dsp.process({}, c, false);
                require(y.left == 0 && y.right == 0, "Coda inattesa dopo reset");
            }
            p::SmartGuard guard;
            guard.prepare(rate);
            double high = 0, base = 0;
            for (int i = 0; i < rate / 4; ++i)
            {
                const float v = 0.1f * std::sin(i * (6.283185307f * 9000 / rate));
                const float y = guard.process(v, 2 * v, 1);
                high += y*y;
                base += 4*v*v;
            }
            require(high < base * 0.45, "Protezione sibilanti inattiva");
        }
        // L'automazione con editor chiuso attraversa tutte le rampe. Il bypass
        // completo deve restituire anche il canale destro originale.
        ParallaxProcessor instance;
        instance.setRateAndBufferSizeDetails(48000, 128);
        instance.prepareToPlay(48000, 128);
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> audio(2, 127);
        for (int pass = 0; pass < 6; ++pass)
        {
            auto patch = instance.bank.capture();
            patch[p::sceneOn] = pass != 0;
            patch[p::voiceMotion] = float(pass & 1);
            patch[p::objectEngine] = float((pass / 2) & 1);
            patch[p::smartGuard] = pass >= 2;
            patch[p::scenePath] = float(pass);
            instance.bank.apply(patch, false);
            p::Patch saved;
            require(p::Bank::decode(p::Bank::encode(patch), saved) && saved == patch, "Preset scena");
            for (int block = 0; block < 20; ++block)
            {
                for (int j = 0; j < 127; ++j)
                {
                    audio.setSample(0, j, 1);
                    audio.setSample(1, j, 0.75f);
                }
                if (pass == 5) instance.processBlockBypassed(audio, midi);
                else instance.processBlock(audio, midi);
                for (int j = 0; j < 127; ++j)
                {
                    const float l = audio.getSample(0,j), r = audio.getSample(1,j);
                    require(std::abs(l) <= 1 && std::abs(r) <= 1, "Picco nella scena");
                    if (pass == 5 && block > 4) require(l == 1 && r == 0.75f, "Bypass scena");
                }
            }
        }
        std::cout << "SCENE_OK sources=4 trajectories=6 rates=4 voice_motion=ok guard=ok mono=ok\n";
    }

    void matching()
    {
        ParallaxProcessor instance;
        instance.setRateAndBufferSizeDetails(48000, 128);
        instance.prepareToPlay(48000, 128);
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> audio(2, 128);
        for (int k = 0; k < 320; ++k)
        {
            for (int i = 0; i < 128; ++i)
            {
                const double t = (k*128+i) * juce::MathConstants<double>::twoPi / 48000;
                const float a = float(0.1 * std::sin(375*t)), b = float(0.1 * std::sin(6000*t));
                const float side = 0.1f * a + 0.3f * b;
                audio.setSample(0, i, a + b + side);
                audio.setSample(1, i, a + b - side);
            }
            instance.processBlock(audio, midi);
        }
        ParallaxEditor editor(instance);
        auto* learn = dynamic_cast<juce::TextButton*>(editor.findChildWithID("learn"));
        require(learn != nullptr, "Acquisizione assente");
        learn->onClick();
        const auto patch = instance.bank.capture();
        require(patch[p::referenceMatch] && std::abs(patch[p::referenceTilt] - 9.54f) < 0.4f
                && std::abs(patch[p::referenceDb] + 13.01f) < 0.4f, "Riferimento per banda");
        const auto balance = [](float tilt)
        {
            p::PseudoStereo engine;
            engine.prepare(48000);
            p::Controls c;
            c.referenceMatch = 1;
            c.tiltGain = tilt;
            double lo = 0, hi = 0, loQ = 0, hiQ = 0;
            for (int i = 0; i < 96000; ++i)
            {
                const double a = i * juce::MathConstants<double>::twoPi / 128;
                const double b = a * 16;
                const float x = float(0.1 * (std::sin(a) + std::sin(b)));
                const auto y = engine.process({x, x}, c, false);
                if (i < 48000) continue;
                const float side = y.left - y.right;
                lo += side*std::sin(a);
                loQ += side*std::cos(a);
                hi += side*std::sin(b);
                hiQ += side*std::cos(b);
            }
            return std::hypot(hi, hiQ) / std::hypot(lo, loQ);
        };
        require(balance(1.7f) > 2 * balance(1), "Reference Tilt non applicato");
    }

    void speakers(const Set& output, int rate, bool mono)
    {
        ParallaxProcessor instance;
        auto layout = instance.getBusesLayout();
        layout.inputBuses.set(0, mono ? Set::mono() : Set::stereo());
        layout.outputBuses.set(0, output);
        require(instance.setBusesLayout(layout), "Negoziazione del bed");
        auto patch = instance.bank.capture();
        patch[p::azimuth] = 150;
        patch[p::elevation] = 55;
        patch[p::lfeSend] = 100;
        patch[p::fixedPan] = 1;
        patch[p::voicePan] = -100;
        instance.bank.apply(patch, false);
        instance.setRateAndBufferSizeDetails(rate, 128);
        instance.prepareToPlay(rate, 128);
        ParallaxEditor editor(instance);
        require(editor.findChildWithID("lfeSend")->getWantsKeyboardFocus(), "LFE non accessibile");
        require(! editor.findChildWithID("fixedPan")->isEnabled()
                && ! editor.findChildWithID("panLeft")->isEnabled()
                && ! editor.findChildWithID("voicePan")->isVisible(), "Pan stereo sul bed multicanale");
        require(instance.getLatencySamples() == 0, "Latenza bed");
        juce::MidiBuffer midi;
        double power[10] {};
        for (int n : { 1, 17, 127, 512, 2048 })
        {
            juce::AudioBuffer<float> audio(output.size(), n);
            audio.clear();
            for (int i = 0; i < n; ++i)
            {
                audio.setSample(0, i, 0.2f);
                audio.setSample(1, i, mono ? -1.0f : 0.2f);
            }
            instance.processBlock(audio, midi);
            for (int channel = 0; channel < output.size(); ++channel)
                for (int i = 0; i < n; ++i)
                {
                    const float x = audio.getSample(channel, i);
                    require(std::isfinite(x) && std::abs(x) <= 1, "Campione del bed non valido");
                    power[channel] += x*x;
                }
            const auto back = output.size() == 6 ? Set::leftSurround : Set::leftSurroundRear;
            require(power[output.getChannelIndexForType(back)] > 0, "Diffusore posteriore sinistro");
            if (output.size() == 10)
                require(power[output.getChannelIndexForType(Set::topSideLeft)]
                        > power[output.getChannelIndexForType(Set::topSideRight)], "Canali di altezza");
        }
        require(power[output.getChannelIndexForType(Set::LFE)] > 0.001, "Mandata LFE");
        juce::AudioBuffer<float> dry(output.size(), 2048);
        dry.clear();
        dry.setSample(0, 2047, 0.25f);
        instance.processBlockBypassed(dry, midi);
        for (int ch = 0; ch < output.size(); ++ch)
            require(dry.getSample(ch, 2047) == (ch == 0 || (mono && ch == 1) ? 0.25f : 0), "Bypass multicanale");
        instance.reset();
        dry.clear();
        instance.processBlock(dry, midi);
        require(dry.getMagnitude(0, 2048) == 0, "Coda dopo reset");
    }

    template<class Predicate>
    void waitUntil(Predicate ready)
    {
        for (int i = 0; i < 500; ++i)
        {
            if (ready()) return;
            juce::Thread::sleep(10);
        }
        throw std::runtime_error("Timeout sincronizzazione");
    }

    void syncScenes()
    {
        ParallaxProcessor a, b;
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("Parallax-" + juce::Uuid().toString());
        require(folder.createDirectory().wasOk(), "Cartella test");
        const auto file = folder.getChildFile("Parallax-Live-1.xml");
        a.setCurrentProgram(3);
        require(a.performance.connectFolder(folder) && b.performance.connectFolder(folder), "Cartella Live");
        waitUntil([&] { return a.performance.store(0); });
        waitUntil([&] { return b.performance.hasScene(0); });
        require(b.bank.current() == 0 && b.performance.recall(0) && b.bank.current() == 3, "Richiamo remoto");
        require(file.replaceWithText("<invalid/>"), "Test XML");
        waitUntil([&] { return b.performance.status().state == p::SyncedScenes::State::invalidXml; });
        require(b.performance.status().detail == file.getFileName(), "Nome file XML errato");
        require(b.performance.recall(0) && b.bank.current() == 3, "Perdita del preset valido");
        require(file.replaceWithText(p::Bank::encode(b.bank.factory(6))), "Nuova versione remota");
        waitUntil([&] { return b.performance.status().state == p::SyncedScenes::State::synced; });
        require(b.performance.status().detail == folder.getFileName(), "Nome cartella sincronizzata errato");
        require(b.bank.current() == 3 && b.performance.recall(0) && b.bank.current() == 6, "Aggiornamento remoto");
        require(b.performance.store(1), "Salvataggio prima della disconnessione");
        a.performance.connectFolder({});
        b.performance.connectFolder({});
        const auto second = folder.getChildFile("Parallax-Live-2.xml");
        p::Patch saved;
        require(p::Bank::decode(second.loadFileAsString(), saved) && saved == b.bank.factory(6),
                "Scrittura persa in disconnessione");
        require(second.deleteFile(), "Pulizia seconda scena");
        require(file.deleteFile() && folder.deleteFile(), "Pulizia test");
    }

    void remote()
    {
        ParallaxProcessor plugin;
        auto& control = plugin.performance;
        require(control.port() == 0 && ! control.syncing() && control.midiId().isEmpty(), "Connessione automatica");
        require(control.store(0), "Salvataggio scena");
        control.enqueueMidi(juce::MidiMessage::controllerEvent(1, 16, 127));
        control.enqueueMidi(juce::MidiMessage::controllerEvent(1, 11, 0));
        control.dispatchMidi();
        const auto patch = plugin.bank.capture();
        require(patch[p::width] == 200 && patch[p::mix] == 0, "MIDI CC");
        control.enqueueMidi(juce::MidiMessage::programChange(1, 0));
        control.dispatchMidi();
        require(plugin.bank.current() == 0, "Program Change MIDI");
        require(! control.dispatchOsc(juce::OSCMessage("/parallax/mix", 7.0f))
                && ! control.dispatchOsc(juce::OSCMessage("/parallax/notAKey", 0.2f))
                && ! control.dispatchOsc(juce::OSCMessage("/parallax/mix", juce::String("x")))
                && ! control.dispatchOsc(juce::OSCMessage("/parallax/scene", int32_t(5))), "OSC non valido");
        juce::DatagramSocket probe(false);
        require(probe.bindToPort(0, "127.0.0.1"), "Porta locale");
        const int port = probe.getBoundPort();
        probe.shutdown();
        require(control.listen(port), "Ricevitore OSC");
        juce::OSCSender sender;
        require(sender.connect("127.0.0.1", port) && sender.send("/parallax/mix", 0.25f), "Invio OSC");
        auto* manager = juce::MessageManager::getInstance();
        juce::Timer::callAfterDelay(500, [manager] { manager->stopDispatchLoop(); });
        manager->runDispatchLoop();
        require(plugin.bank.capture()[p::mix] == 25, "OSC locale a editor chiuso");
        require(control.listen(0) && control.port() == 0, "Arresto OSC");
    }
}

int main()
{
    try
    {
        juce::ScopedJuceInitialiser_GUI gui;
        stereo();
        voiceScene();
        rotations();
        multiVoice();
        sceneBlocks();
        steadyCopies();
        matching();
        for (int rate : { 44100, 48000, 96000 })
            for (bool mono : { false, true })
            {
                speakers(Set::create5point1(), rate, mono);
                speakers(Set::create7point1point2(), rate, mono);
            }
        syncScenes();
        remote();
        std::cout << "NEXT_GEN_OK beds=2 neural=ok live=ok midi=ok osc=ok scenes=ok\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
