#pragma once

#include <array>

namespace parallax
{
    enum class Wave { sine, triangle, square, random, draw };
    enum class Ensemble { off, dual, quad, cross, swarm, blackHole, tornado, mirror, chaos };
    enum class CopyPath { inherit, orbit, eight, spiral, draw };
    inline constexpr int maxCopies = 8;

    struct VoicePoint
    {
        float az = 0, el = 0, distance = 1, level = 0, delayMs = 0, semitones = 0, spin = 0;
        float tilt = 0;
        CopyPath path = CopyPath::inherit;
    };

    enum class Rotation { original, shortest, full, multi, infinite, boomerang, vortex };

    struct SceneControls
    {
        float enabled = 0, objects = 0, reactive = 0, guard = 0;
        int path = 0;
        float speed = 0.18f, size = 0.35f, focus = 0.8f, doppler = 0;
        float levelDrive = 0.65f, pitchDrive = 0.6f, toneDrive = 0.5f, pulseDrive = 0.55f;
        VoicePoint main { 30, 0, 1 };
        std::array<VoicePoint, maxCopies> copies {};
        Rotation rotation = Rotation::original;
        float acceleration = 1;
        int turns = 3;
        bool clockwise = false, restart = false;
        Ensemble multi = Ensemble::off;
        int voices = 6;
        bool sync = true, distribute = true;
        float multiMix = 1;
        float multiWeight() const noexcept { return multi == Ensemble::off ? 0 : multiMix; }
        int copyCount() const noexcept
        {
            switch (multi)
            {
                case Ensemble::off: return 3;
                case Ensemble::dual: case Ensemble::cross: case Ensemble::mirror: return 2;
                case Ensemble::quad: return 4;
                default: return voices < 2 ? 2 : voices > maxCopies ? maxCopies : voices;
            }
        }
    };

    // Un campione di controllo. Le percentuali sono rapporti, il guadagno è lineare.
    struct Controls
    {
        float width = 1, motion = 0, rateHz = 0.25f, depth = 0.5f;
        std::array<float, 3> character { 1, 0, 0 };
        float bassMonoHz = 120, transientPreserve = 0.75f, monoSafe = 1, mix = 1, gain = 1;
        Wave shape = Wave::sine;
        float phaseOffset = 0.5f, humanize = 0, lowMotion = 0, highMotion = 1, monoCheck = 0;
        bool oneShot = false, trigger = false;
        std::array<float, 8> curve { 0, 0.71f, 1, 0.71f, 0, -0.71f, -1, -0.71f };
        float autoMode = 0, referenceMatch = 0, referencePower = 0.031622777f;
        float fullAutoPan = 0, panDepth = 1, panReverse = 0;
        float spatial = 0, orbit = 0, vertical = 0, ambisonic = 0;
        float azimuthDeg = 35, elevationDeg = 0;
        float neuralStereo = 0, artifactGuard = 0, liveMode = 0, tiltGain = 1, lfeSend = 0;
        float fixedPan = 0, voicePan = 0;
        SceneControls scene;
    };
}
