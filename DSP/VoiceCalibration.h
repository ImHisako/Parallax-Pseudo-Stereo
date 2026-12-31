#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>

namespace parallax
{
    // L'editor invia solo comandi. Il thread audio possiede i filtri e
    // gli accumulatori. Nessun campione viene registrato o conservato.
    class VoiceCalibration
    {
    public:
        enum class Status { idle, requested, listening, quiet, overload, ready };
        struct Suggestion
        {
            int width, bass, transient, motion;
        };

        void prepare(double rate) noexcept
        {
            cancel();
            frameSize = std::max(1, int(std::round(0.020 * rate)));
            lowPole = -std::expm1(-6.283185307 * 180 / rate);
            const double g = std::tan(3.141592654 * std::min(3200.0 / rate, 0.45));
            highPole = g / (1 + g);
        }

        void start() noexcept { state.store(Status::requested); }
        void cancel() noexcept { state.store(Status::idle); }
        Status status() const noexcept { return state.load(); }
        float progress() const noexcept { return status() == Status::requested ? 0 : completed.load() / float(windows); }

        // Consultare sul thread dell'editor dopo ready. Un nuovo avvio è
        // possibile solo tramite un comando esplicito dello stesso thread.
        Suggestion suggestion() const noexcept { return result; }

        void process(const float* left, const float* right, int frames) noexcept
        {
            auto current = status();
            if (current == Status::requested)
            {
                if (! state.compare_exchange_strong(current, Status::listening)) return;
                stats = {};
                completed.store(0);
            }
            else if (current != Status::listening) return;

            auto& t = stats;
            for (int i = 0; i < frames; ++i)
            {
                const double x = 0.5 * (double(left[i]) + right[i]);
                if (! std::isfinite(x) || std::abs(left[i]) >= 1 || std::abs(right[i]) >= 1)
                    return finish(Status::overload);
                t.low += lowPole * (x - t.low);
                // Passa-alto bilineare con guadagno unitario a Nyquist.
                const double high = (x - t.high) * (1 - highPole);
                t.high += 2 * highPole * (x - t.high);
                t.sum += x;
                t.power += x * x;
                t.bass += t.low * t.low;
                t.bright += high * high;
                t.peak = std::max(t.peak, std::abs(x));
                if (++t.samples < frameSize) continue;

                // Solo finestre attive sopra -50 dBFS RMS, esclusa la DC.
                const double dc = t.sum * t.sum / frameSize;
                const double ac = t.power - dc;
                if (ac > 1.e-5 * frameSize)
                {
                    ++t.active;
                    t.warmth += std::clamp((t.bass - dc) / ac, 0.0, 1.0);
                    t.brightness += std::min(1.0, t.bright / ac);
                    t.attack += std::clamp((t.peak * std::sqrt(frameSize / t.power) - 1.5) / 3.0, 0.0, 1.0);
                }
                t.samples = 0;
                t.sum = t.power = t.bass = t.bright = t.peak = 0;
                completed.store(++t.windowsDone, std::memory_order_relaxed);
                if (t.windowsDone == windows)
                {
                    if (t.active < 50) return finish(Status::quiet);
                    // Regole conservative per la voce. Più energia grave
                    // alza Bass Mono, attacchi e sibilanti riducono il moto.
                    const double warm = t.warmth / t.active;
                    const double bright = std::min(1.0, 3 * t.brightness / t.active);
                    const double attack = t.attack / t.active;
                    const auto rounded = [](double v) { return int(std::lround(v)); };
                    result = { rounded(122 - 32 * warm - 30 * bright - 16 * attack),
                               rounded(100 + 100 * warm),
                               rounded(72 + 18 * attack + 9 * bright),
                               rounded(24 - 12 * attack - 7 * bright - 4 * warm) };
                    return finish(Status::ready);
                }
            }
        }

    private:
        void finish(Status next) noexcept
        {
            auto expected = Status::listening;
            state.compare_exchange_strong(expected, next);
        }
        static constexpr int windows = 200;
        static_assert(std::atomic<Status>::is_always_lock_free && std::atomic<int>::is_always_lock_free);
        std::atomic<Status> state { Status::idle };
        std::atomic<int> completed { 0 };
        int frameSize = 960;
        double lowPole = 0, highPole = 0;
        struct Accumulators
        {
            int windowsDone = 0, active = 0, samples = 0;
            double low = 0, high = 0, sum = 0, power = 0, bass = 0, bright = 0, peak = 0;
            double warmth = 0, brightness = 0, attack = 0;
        } stats;
        Suggestion result {};
    };
}
