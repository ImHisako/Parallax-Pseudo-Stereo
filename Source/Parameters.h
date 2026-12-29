#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace parallax
{
    // L'indice fa parte del contratto con VST2. Aggiungere i nuovi controlli in coda.
    enum Key { width, motion, rate, depth, character, bassMono, transientPreserve,
               monoSafe, mix, outputGain, rateSync, count };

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
        { "rateSync",          "Rate Sync",          "Sync",    "",   0,       5, 1,      0 }
    }};

    using State = juce::AudioProcessorValueTreeState;
    State::ParameterLayout makeLayout();
    void saveState(State&, juce::MemoryBlock&);
    bool restoreState(State&, const void*, int);
}
