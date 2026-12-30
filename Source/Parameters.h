#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace parallax
{
    // L'indice fa parte del contratto con VST2. Aggiungere i nuovi controlli in coda.
    enum Key { width, motion, rate, depth, character, bassMono, transientPreserve,
               monoSafe, mix, outputGain, rateSync, shape, phaseOffset, humanize, oneShot,
               trigger, lowMotion, highMotion, monoCheck, curve0, curve1, curve2, curve3,
               curve4, curve5, curve6, curve7, autoMode, referenceMatch, referenceDb,
               fullAutoPan, panDepth, panReverse, spatialMode, azimuth, elevation,
               neuralStereo, artifactGuard, liveMode, referenceTilt, lfeSend, fixedPan, voicePan, count };

    struct Definition
    {
        const char* id;
        const char* name;
        const char* shortName;
        const char* unit;
        float low, high, step, initial;
    };

    inline constexpr std::array<Definition, count> definitions {{
        { "width",             "Width",              "Width",   "%",  0,     200, 0.1f, 100 },
        { "motion",            "Motion",             "Motion",  "%",  0,     100, 0.1f,   0 },
        { "rate",              "Rate",               "Rate",    "Hz", 0.01f,  10, 0.01f,  0.25f },
        { "depth",             "Depth",              "Depth",   "%",  0,     100, 0.1f,  50 },
        { "character",         "Character",          "Char",    "",   0,       2, 1,      0 },
        { "bassMono",          "Bass Mono",          "Bass",    "Hz", 20,    500, 1,    120 },
        { "transientPreserve", "Transient Preserve", "Trans",   "%",  0,     100, 0.1f,  75 },
        { "monoSafe",          "Mono Safe",          "Safe",    "",   0,       1, 1,      1 },
        { "mix",               "Mix",                "Mix",     "%",  0,     100, 0.1f, 100 },
        { "outputGain",        "Output Gain",        "OutGain", "dB",-24,     12, 0.1f,   0 },
        { "rateSync",          "Rate Sync",          "Sync",    "",   0,       5, 1,      0 },
        { "shape",             "Shape",              "Shape",   "",   0,       4, 1,      0 },
        { "phaseOffset",       "Phase Offset",       "Phase",   "deg",0,     360, 1,    180 },
        { "humanize",          "Humanize",           "Human",   "%",  0,     100, 0.1f,   0 },
        { "oneShot",           "One Shot",           "OneShot", "",   0,       1, 1,      0 },
        { "trigger",           "Trigger",            "Trigger", "",   0,       1, 1,      0 },
        { "lowMotion",         "Low Motion",         "LowMov",  "%",  0,     100, 0.1f,   0 },
        { "highMotion",        "High Motion",        "HighMov", "%",  0,     100, 0.1f, 100 },
        { "monoCheck",         "Mono Check",         "MonoChk", "",   0,       1, 1,      0 },
        { "curve0",            "Curve 1",            "Curve1",  "%",-100,     100, 1,      0 },
        { "curve1",            "Curve 2",            "Curve2",  "%",-100,     100, 1,     71 },
        { "curve2",            "Curve 3",            "Curve3",  "%",-100,     100, 1,    100 },
        { "curve3",            "Curve 4",            "Curve4",  "%",-100,     100, 1,     71 },
        { "curve4",            "Curve 5",            "Curve5",  "%",-100,     100, 1,      0 },
        { "curve5",            "Curve 6",            "Curve6",  "%",-100,     100, 1,    -71 },
        { "curve6",            "Curve 7",            "Curve7",  "%",-100,     100, 1,   -100 },
        { "curve7",            "Curve 8",            "Curve8",  "%",-100,     100, 1,    -71 },
        { "autoMode",          "Auto",               "Auto",    "",    0,       1, 1,      0 },
        { "referenceMatch",    "Reference Match",    "Match",   "",    0,       1, 1,      0 },
        { "referenceDb",       "Reference S/M",      "RefSM",   "dB",-42,       0, 0.1f, -15 },
        { "fullAutoPan",       "Full Auto Pan",      "FullPan", "",    0,       1, 1,      0 },
        { "panDepth",          "Pan Depth",          "PanDpth", "%",   0,     100, 0.1f, 100 },
        { "panReverse",        "Reverse",            "Reverse", "",    0,       1, 1,      0 },
        { "spatialMode",       "Spatial Mode",       "Spatial", "",    0,       4, 1,      0 },
        { "azimuth",           "Azimuth",            "Azimuth", "deg",-180,   180, 1,     35 },
        { "elevation",         "Elevation",          "Elev",    "deg", -90,    90, 1,      0 },
        { "neuralStereo",      "Neural Stereo",      "Neural",  "",    0,      1, 1,      0 },
        { "artifactGuard",     "Artifact Guard",     "Guard",   "",    0,      1, 1,      0 },
        { "liveMode",          "Live Mode",          "Live",    "",    0,      1, 1,      0 },
        { "referenceTilt",     "Reference Tilt",     "RefTilt", "dB", -12,    12, 0.1f,   0 },
        { "lfeSend",           "LFE Send",           "LFE",     "%",   0,    100, 1,      0 },
        { "fixedPan",          "Fixed Position",     "Fixed",   "",    0,      1, 1,      0 },
        { "voicePan",          "Voice Pan",          "VcePan",  "%",-100,    100, 1,      0 }
    }};

    using State = juce::AudioProcessorValueTreeState;
    State::ParameterLayout makeLayout();
    void saveState(State&, juce::MemoryBlock&);
    bool restoreState(State&, const void*, int);
}
