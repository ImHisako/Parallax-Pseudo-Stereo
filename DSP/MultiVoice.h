#pragma once
#include "Spatial.h"

namespace parallax
{
    // Geometria in coordinate AmbiX. Un intervallo di 64 giri contiene
    // periodi interi di tutte le modulazioni, anche a velocità negativa.
    class MultiVoice
    {
    public:
        struct Point { Direction direction; float distance; };

        void reset() noexcept { *this = {}; }

        void advance(const SceneControls& s, double seconds) noexcept
        {
            const double step = s.acceleration * seconds;
            const auto update = [=](Clock& clock, double target)
            {
                clock.speed += std::clamp(target - clock.speed, -step, step);
                clock.phase += clock.speed * seconds;
                clock.travel += std::abs(clock.speed) * seconds;
                if (clock.phase >= 64) clock.phase -= 64;
                if (clock.phase < 0) clock.phase += 64;
                if (clock.travel >= 4) clock.travel -= 4;
            };
            if (s.sync)
            {
                update(shared, s.clockwise ? -s.speed : s.speed);
                wasShared = true;
                return;
            }
            if (wasShared) free.fill(shared);
            wasShared = false;
            for (size_t i = 0; i < free.size(); ++i)
                update(free[i], s.copies[i].spin);
            shared = free[0];
        }

        Point position(const Controls& c, int i) const noexcept
        {
            const auto& s = c.scene;
            // In modalità specchio B segue anche i percorsi personalizzati di A.
            const bool mirror = s.multi == Ensemble::mirror && i == 1;
            const int j = mirror ? 0 : i;
            const auto& v = s.copies[size_t(j)];
            const auto& clock = s.sync || wasShared ? shared : free[size_t(j)];
            const float t = float(clock.phase);
            const float f = float(j) / float(s.copyCount());
            const float start = s.distribute ? f + 0.125f : v.az / 360;
            float az = start + t, el = v.el, tilt = v.tilt;
            float distance = s.copies[size_t(i)].distance;
            const float angle = tau * t;
            if (v.path == CopyPath::inherit)
            {
                switch (s.multi)
                {
                    case Ensemble::dual:
                        if (s.sync && j == 1) az = start - t;
                        break;
                    case Ensemble::cross:
                        if (j == 1) tilt += 90;
                        break;
                    case Ensemble::swarm:
                    {
                        const float a = angle * (13 + j * 2) / 64 + 17 * f;
                        az = start + t * (44 + j * 7) / 64 + 0.17f * std::sin(a);
                        el += 32 * std::sin(a * 2);
                        distance *= 1 + 0.36f * std::cos(a);
                        break;
                    }
                    case Ensemble::blackHole:
                    {
                        // Tre giri in avvicinamento, uno per il rientro morbido.
                        const float u = float(clock.travel * 0.25) + f;
                        const float cycle = u - std::floor(u);
                        const float inward = std::min(cycle / 0.75f, (1 - cycle) * 4);
                        distance += (0.3f - distance) * inward * inward * (3 - 2 * inward);
                        break;
                    }
                    case Ensemble::tornado:
                        az = start + t * (40 + 10 * j) / 64;
                        el = 0.4f * el + 108 * (float(j) / float(s.copyCount() - 1) - 0.5f)
                             + 12 * std::sin(angle + tau * f);
                        break;
                    case Ensemble::chaos:
                    {
                        const float a = angle * (19 + j) / 64 + 13 * f;
                        const float b = angle * (37 - j) / 64 + 29 * f;
                        az = start + 0.61f * std::sin(a) + 0.36f * std::cos(b);
                        el += 48 * std::sin(b + 1.4f * std::cos(a));
                        distance *= 1 + 0.53f * std::cos(2 * a - b);
                        break;
                    }
                    default: break;
                }
            }
            else if (v.path == CopyPath::eight)
            {
                az = start + 0.25f * std::sin(angle);
                el += 39 * std::sin(2 * angle);
            }
            else if (v.path == CopyPath::spiral)
            {
                az += t;
                el += 46 * std::sin(angle);
                distance *= 1 + 0.5f * std::cos(angle);
            }
            else if (v.path == CopyPath::draw)
            {
                const float index = 8 * t;
                const auto k = size_t(index);
                const auto a = c.curve[k & 7], b = c.curve[(k + 1) & 7];
                az = start + (a + (b - a) * (index - float(k))) / 3;
            }
            const float elevation = std::clamp(el, -89.0f, 89.0f) * rad;
            const float h = std::cos(elevation);
            Direction d { h * std::cos(tau * az), h * std::sin(tau * az), std::sin(elevation) };
            if (tilt != 0)
            {
                const float co = std::cos(tilt * rad), si = std::sin(tilt * rad);
                d = { co * d.x - si * d.z, d.y, si * d.x + co * d.z };
            }
            if (mirror) d = { -d.x, -d.y, -d.z };
            return { d, std::clamp(distance, 0.3f, 6.0f) };
        }

    private:
        static constexpr float tau = 6.28318530718f, rad = tau / 360;
        struct Clock { double phase = 0, travel = 0, speed = 0; };
        Clock shared;
        std::array<Clock, maxCopies> free {};
        bool wasShared = false;
    };
}
