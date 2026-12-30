#include "DSP/PseudoStereo.h"
#include <iostream>
#include <limits>
#include <stdexcept>

namespace
{
    namespace p = parallax;
    constexpr double tau = 6.283185307179586;

    void require(bool ok, const char* message)
    {
        if (! ok)
            throw std::runtime_error(message);
    }

    float tone(int i, int hz, int rate = 48000)
    {
        return float(0.15 * std::sin(tau * hz * i / rate));
    }

    void analysis()
    {
        // Il ramo DSP senza JUCE può lavorare con FTZ disattivato. Dopo
        // un attacco il guadagno residuo deve azzerarsi anche su un tono.
        const p::AnalysisSettings settings { 48000 };
        p::AttackEnvelope env;
        const float rise = settings.follow(settings.fastMs);
        const float average = settings.follow(settings.slowMs);
        const float release = settings.follow(settings.releaseMs);
        require(env.update(0.1f, rise, average, release) > 0.5f, "Attacco assente");
        for (int i = 0; i < 144000; ++i)
        {
            env.update(0.1f, rise, average, release);
            require(env.mask == 0 || std::isnormal(env.mask), "Inviluppo subnormale");
        }
        require(env.mask == 0, "Coda residua dell'inviluppo");
        p::Analysis analyser;
        analyser.prepare({ 48000 });
        for (int i = 0; i < 511; ++i)
            analyser.process(0, 0, 1);
        require(analyser.spectrum().frames == 0, "FFT anticipata");
        analyser.process(0, 0, 1);
        require(analyser.spectrum().frames == 1 && analyser.spectrum().source == p::SourceKind::quiet,
                "Primo frame o silenzio errato");
        for (int i = 0; i < 128; ++i)
            analyser.process(tone(i, 6000), 0, 1);
        require(analyser.spectrum().frames == 2 && analyser.spectrum().flux[1] > 0.9f
                && analyser.spectrum().source == p::SourceKind::attack, "Hop o attacco FFT errato");
        for (int i = 128; i < 48000; ++i)
        {
            const float high = tone(i, 6000);
            analyser.process(high, high, 1);
        }
        const auto& spectrum = analyser.spectrum();
        require(spectrum.source == p::SourceKind::tonal && spectrum.energy[1] > spectrum.energy[0] * 1000,
                "Tono alto non riconosciuto");
        require(analyser.band(1).need < 0.23f, "Nessuna riduzione su stereo gia' ampio");
        for (int i = 0; i < 48000; ++i)
            analyser.process(tone(i, 750), 0, 1);
        require(spectrum.energy[0] > spectrum.energy[1] * 1000 && analyser.band(0).need > 0.98f,
                "Banda bassa mono esclusa");
        require(analyser.band(0).mask < 0.05f, "Tono sostenuto trattato come transiente");
        // Spettro largo ripetibile, senza dipendenze da un generatore casuale.
        for (int i = 0; i < 4096; ++i)
            analyser.process(i % 128 == 0 ? 0.2f : 0.0f, 0, 1);
        require(spectrum.source == p::SourceKind::broad, "Spettro largo non riconosciuto");
        analyser.prepare({ 48000 });
        const auto allowed = analyser.process(0.8f, 0, 1);
        require(analyser.band(1).mask > 0.99f && std::abs(allowed[1]) < 1.e-6f,
                "Attacco inviato al decorrelatore");
    }

    void feedback()
    {
        p::AdaptiveWidth controller;
        controller.prepare(48000);
        for (int i = 0; i < 4799; ++i)
        {
            const float x = tone(i, 1000);
            controller.observe({ x, -x }, true, 1);
        }
        require(controller.get() == 1 && controller.correlation().value < -0.999f,
                "Intervento prima di 50 ms di correlazione bassa");
        float prev = 1;
        for (int i = 4799; i < 24000; ++i)
        {
            const float x = tone(i, 1000);
            controller.observe({ x, -x }, true, 1);
            require(std::abs(prev - controller.get()) < 0.001f, "Scatto del controllo adattivo");
            prev = controller.get();
        }
        require(prev < 0.5f, "Manca la riduzione per correlazione bassa");
        for (int i = 0; i < 48000; ++i)
        {
            const float x = tone(i, 1000);
            controller.observe({ x, x }, true, 1);
        }
        require(controller.get() > prev && controller.get() < 1
                && controller.correlation().value > 0.999f, "Rientro Mono Safe errato");
        for (int i = 0; i < 96000; ++i)
            controller.observe({ 0.25f, -0.25f }, true, 0);
        require(! controller.correlation().valid && controller.get() == 1,
                "DC valido o correzione residua con Mono Safe disattivato");
    }

    void motion()
    {
        p::Controls c;
        c.motion = c.depth = 1;
        c.rateHz = 4;
        for (auto wave : { p::Wave::sine, p::Wave::triangle, p::Wave::square,
                           p::Wave::random, p::Wave::draw })
        {
            c.shape = wave;
            p::Motion lfo;
            lfo.prepare(48000);
            c.phaseOffset = 0;
            for (int i = 0; i < 12000; ++i)
                require(lfo.process(c) == 0, "Offset nullo con movimento residuo");
            c.phaseOffset = 0.5f;
            float peak = 0, prev = 0;
            for (int i = 0; i < 48000; ++i)
            {
                const float v = lfo.process(c);
                require(std::abs(v - prev) < 0.011f && std::abs(v) <= 1, "Salto o instabilita' LFO");
                peak = std::max(peak, std::abs(v));
                prev = v;
            }
            require(peak > 0.2f, "Forma LFO inattiva");
        }
        c.shape = p::Wave::draw;
        c.curve.fill(0.5f);
        p::Motion flat;
        flat.prepare(48000);
        for (int i = 0; i < 12000; ++i)
            require(flat.process(c) == 0, "Draw ignora la curva");
        p::Motion first, second;
        first.prepare(48000);
        second.prepare(48000);
        c.shape = p::Wave::sine;
        c.oneShot = true;
        auto varying = c;
        varying.humanize = 1;
        float difference = 0;
        for (int i = 0; i < 12002; ++i)
        {
            if (i < 11999)
                require(! first.complete() && ! second.complete(), "One Shot finito in anticipo");
            difference += std::abs(first.process(c) - second.process(varying));
        }
        require(first.complete() && second.complete() && difference > 1, "One Shot o Humanize errato");
        for (int i = 0; i < 6000; ++i)
            first.process(c);
        require(first.process(c) == 0, "One Shot ripetuto senza comando");
        c.trigger = true;
        for (int i = 0; i < 3000; ++i)
            first.process(c);
        require(! first.complete() && first.process(c) > 0.9f, "Trigger inefficace");
    }

    void bandsAndSum(int rate)
    {
        p::PseudoStereo moving, still;
        moving.prepare(rate);
        still.prepare(rate);
        p::Controls c;
        c.motion = c.depth = 1;
        c.rateHz = 5;
        c.monoSafe = 0;
        auto fixed = c;
        fixed.motion = 0;
        double low = 0, high = 0, sumIn = 0, sumOut = 0;
        for (int i = 0; i < rate; ++i)
        {
            const float x = tone(i, i < rate / 2 ? 400 : 6000, rate);
            const auto v = moving.process({ x, x }, c, false);
            const auto w = still.process({ x, x }, fixed, false);
            require(std::abs(v.left + v.right - 2 * x) < 1.e-6f, "Errore istantaneo L+R");
            sumIn += 4.0 * x * x;
            sumOut += std::pow(double(v.left) + v.right, 2);
            if (i > rate / 4 && i < rate / 2) low += std::abs(v.left - w.left);
            if (i > 3 * rate / 4) high += std::abs(v.left - w.left);
        }
        require(std::abs(sumOut / sumIn - 1) < 1.e-6, "Perdita energetica L+R");
        require(high > rate * 0.005 && low < 0.02 * high, "Low/High Motion non separati");
        const auto invalid = std::numeric_limits<float>::quiet_NaN();
        moving.process({ invalid, invalid }, c, false);
        const auto next = moving.process({ 0.1f, 0.1f }, c, false);
        require(std::isfinite(next.left) && std::isfinite(next.right), "Stato contaminato da NaN");
    }

    void steadyLevel()
    {
        p::PseudoStereo processor;
        processor.prepare(48000);
        p::Controls c;
        double minPower = 1.e10, maxPower = 0;
        // Dopo 500 ms confronta 30 finestre da 50 ms a tono costante.
        for (int window = 0; window < 40; ++window)
        {
            double power = 0;
            for (int i = 0; i < 2400; ++i)
            {
                const float x = tone(i, 1000);
                const auto y = processor.process({ x, x }, c, false);
                power += (y.left - y.right) * (y.left - y.right);
                require(std::abs(y.left + y.right - 2 * x) < 1.e-6f, "Pompaggio sul centro");
            }
            if (window >= 10)
            {
                minPower = std::min(minPower, power);
                maxPower = std::max(maxPower, power);
            }
        }
        const double swing = 10 * std::log10(maxPower / minPower);
        std::cout << "Escursione Side a regime " << swing << " dB\n";
        require(minPower > 1.e-5 && swing < 0.1, "Pompaggio del Side a livello costante");
    }
}

int main()
{
    try
    {
        analysis();
        feedback();
        motion();
        for (int rate : { 44100, 48000, 96000 })
            bandsAndSum(rate);
        steadyLevel();
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
