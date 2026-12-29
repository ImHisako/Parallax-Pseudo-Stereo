#pragma once

namespace parallax_driver
{
    enum class Step { check, stage, connect, ready, closed };

    struct Result
    {
        Step step = Step::check;
        unsigned long failure = 0, cleanup = 0;
    };

    // Il pacchetto diventa nostro solo se la copia esclusiva ha avuto successo.
    // Chiudere prima il dispositivo, anche dopo un timeout della callback PnP.
    template<class Session>
    Result runTemporary(Session& session)
    {
        Result result;
        bool staged = false;
        try
        {
            session.check();
            result.step = Step::stage;
            session.stage();
            staged = true;
            result.step = Step::connect;
            session.connect();
            result.step = Step::ready;
            session.hold();
            result.step = Step::closed;
        }
        catch (unsigned long error) { result.failure = error; }

        if (staged)
        {
            session.disconnect();
            try { session.cleanup(); }
            catch (unsigned long error) { result.cleanup = error; }
        }
        return result;
    }
}
