#pragma once

#include <array>

namespace parallax
{
    enum class Wave { sine, triangle, square, random, draw };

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
    };
}
