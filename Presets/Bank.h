#pragma once
#include "Source/Parameters.h"

namespace parallax
{
    using Patch = std::array<float, count>;

    class Bank
    {
    public:
        static constexpr int programs = 8; // Init e sette preset di fabbrica.
        explicit Bank(State&);
        Patch capture() const noexcept;
        void apply(const Patch&, bool gestures);
        int current() const noexcept;
        const juce::String& name(int i) const { return names[size_t(i)]; }
        const Patch& factory(int i) const { return patches[size_t(i)]; }
        static juce::String encode(const Patch&);
        static bool decode(const juce::String&, Patch&);

    private:
        std::array<juce::String, programs> names;
        std::array<Patch, programs> patches {};
        std::array<juce::RangedAudioParameter*, count> params {};
        std::array<std::atomic<float>*, count> raw {};
    };
}
