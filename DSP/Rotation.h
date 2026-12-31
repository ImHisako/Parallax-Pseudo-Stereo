#pragma once
#include "Controls.h"
#include <algorithm>
#include <cmath>

namespace parallax
{
    // Unità interne in giri, secondi e giri/s. Aggiornamento sulla griglia
    // della scena, indipendente dal blocco e dal tempo musicale dell'host.
    class SceneRotation
    {
    public:
        void reset() noexcept { *this = {}; }

        void track(float azimuth) noexcept
        {
            mode = Rotation::original;
            position = wrap(azimuth / 360.0);
            valid = true;
            velocity = 0;
        }

        VoicePoint next(const SceneControls& s, float speed, double dt) noexcept
        {
            auto p = s.main;
            const double target = p.az / 360.0;
            const double sign = s.clockwise ? -1.0 : 1.0;
            const bool finite = s.rotation == Rotation::full || s.rotation == Rotation::multi;
            const bool bounce = s.rotation == Rotation::boomerang;
            const bool newMode = ! valid || s.rotation != mode;
            const bool start = newMode || s.restart != trigger ||
                               (s.clockwise != reverse && (finite || bounce)) ||
                               (s.rotation == Rotation::multi && s.turns != turns);
            if (! valid) position = target;
            if (start)
            {
                phase = 0;
                leg = sign;
                if (newMode) velocity = 0;
            }
            if (s.rotation == Rotation::shortest)
                remaining = shortest(target - position, sign);
            else if (finite || bounce)
            {
                if (start || (remaining == 0 && target != anchor))
                {
                    // Uno o più giri completi, poi l'arco fino all'ancora.
                    const double extra = wrap(sign * (target - position));
                    remaining = sign * ((s.rotation == Rotation::multi ? s.turns : 1)
                                        + (extra > 0.999999 ? 0.0 : extra));
                }
                else if (target != anchor)
                {
                    // Un trascinamento produce molti eventi. Non accodare
                    // un giro per ogni punto del mouse o dell'automazione.
                    remaining += shortest(target - anchor, sign);
                    remaining = std::clamp(remaining, -9.0, 9.0);
                }
            }
            else
            {
                // Orbita e vortice conservano la fase durante un'inversione.
                if (start) phase = wrap(position - target);
                position = wrap(target + phase);
            }
            valid = true;
            mode = s.rotation;
            anchor = target;
            trigger = s.restart;
            reverse = s.clockwise;
            turns = s.turns;
            const bool continuous = mode == Rotation::infinite || mode == Rotation::vortex;
            const double accel = s.acceleration;
            const double desired = continuous ? sign * speed
                : std::copysign(std::min(double(speed), std::sqrt(2 * accel * std::abs(remaining))), remaining);
            velocity += std::clamp(desired - velocity, -accel * dt, accel * dt);
            double step = velocity * dt;
            if (continuous)
                phase = wrap(phase + step);
            else if (remaining == 0 || (step * remaining > 0 && std::abs(step) >= std::abs(remaining)))
            {
                step = remaining;
                velocity = 0;
                if (bounce) leg = -leg;
                remaining = bounce ? leg : 0;
            }
            else remaining -= step;
            position = wrap(position + step);
            p.az = float(360 * position);
            if (mode == Rotation::vortex)
                p.distance = vortexDistance(p.distance, float(phase));
            return p;
        }

        static float vortexDistance(float base, float turn) noexcept
        {
            return std::clamp(base * (1 + 0.65f * std::sin(6.283185307f * turn)), 0.3f, 6.0f);
        }

    private:
        static double wrap(double x) noexcept { return x - std::floor(x); }
        static double shortest(double x, double sign) noexcept
        {
            const double v = wrap(x + 0.5) - 0.5;
            return std::abs(v) == 0.5 ? sign * 0.5 : v;
        }
        Rotation mode = Rotation::original;
        double position = 0, velocity = 0, remaining = 0, anchor = 0, phase = 0, leg = 1;
        int turns = 0;
        bool valid = false, trigger = false, reverse = false;
    };
}
