#pragma once

#include "Source/Parameters.h"
#include <cmath>

namespace parallax
{
    // Valori per il DSP. Le percentuali sono rapporti, Output Gain è lineare.
    struct Controls
    {
        float width, motion, rateHz, depth;
        std::array<float, 3> character;
        float bassMonoHz, transientPreserve, monoSafe, mix, gain;
    };

    class ParameterSmoothing
    {
    public:
        explicit ParameterSmoothing(State& state)
        {
            for (size_t i = 0; i < raw.size(); ++i)
                raw[i] = state.getRawParameterValue(definitions[i].id);
        }

        void prepare(double sampleRate)
        {
            updateTargets(0.0);
            for (auto& ramp : ramps)
                ramp.reset(sampleRate, 0.020);
        }

        bool needsTempo() const noexcept { return read(rateSync) != 0; }

        void updateTargets(double bpm) noexcept
        {
            const auto division = static_cast<size_t>(read(rateSync));
            constexpr std::array<double, 6> beats { 0, 4, 2, 1, 0.5, 0.25 };
            const auto synced = division > 0 && division < beats.size() && std::isfinite(bpm) && bpm > 0;
            ramps[width].setTargetValue(read(width) * 0.01f);
            ramps[motion].setTargetValue(read(motion) * 0.01f);
            ramps[rate].setTargetValue(synced ? float(bpm / (60.0 * beats[division])) : read(rate));
            ramps[depth].setTargetValue(read(depth) * 0.01f);
            ramps[bassMono].setTargetValue(read(bassMono));
            ramps[transientPreserve].setTargetValue(read(transientPreserve) * 0.01f);
            ramps[monoSafe].setTargetValue(read(monoSafe));
            ramps[mix].setTargetValue(read(mix) * 0.01f);
            ramps[outputGain].setTargetValue(juce::Decibels::decibelsToGain(read(outputGain)));

            // Una rampa per profilo evita di passare dal profilo intermedio
            // durante una transizione diretta Natural -> Diffuse.
            const auto selected = int(read(character));
            for (int i = 0; i < 3; ++i)
                ramps[count + i].setTargetValue(selected == i ? 1.0f : 0.0f);
        }

        Controls next() noexcept
        {
            return { step(width), step(motion), step(rate), step(depth),
                     { step(count), step(count + 1), step(count + 2) },
                     step(bassMono), step(transientPreserve), step(monoSafe), step(mix), step(outputGain) };
        }

    private:
        float read(Key key) const noexcept { return raw[key]->load(std::memory_order_relaxed); }
        float step(int index) noexcept { return ramps[static_cast<size_t>(index)].getNextValue(); }
        std::array<std::atomic<float>*, count> raw {};
        std::array<juce::SmoothedValue<float>, count + 3> ramps;
    };
}
