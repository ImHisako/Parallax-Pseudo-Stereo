#pragma once
#include "DSP/Controls.h"

#include "DSP/Correlation.h"
#include <array>
#include <atomic>
#include <cstdint>

namespace parallax
{
    // Un solo produttore audio, un solo lettore (editor). Pubblicazione una
    // volta per blocco. Se la GUI resta indietro perdiamo solo letture grafiche.
    class MeterFeed
    {
    public:
        struct Sample { Stereo scene, output; };
        static constexpr unsigned capacity = 16384;
        static_assert(std::atomic<unsigned>::is_always_lock_free);
        static_assert(std::atomic<bool>::is_always_lock_free);

        void start() noexcept
        {
            readIndex.store(writeIndex.load(std::memory_order_acquire), std::memory_order_release);
            open.store(true, std::memory_order_release);
        }
        void stop() noexcept { open.store(false, std::memory_order_release); }

        bool beginBlock() noexcept
        {
            cursor = writeIndex.load(std::memory_order_relaxed);
            limit = open.load(std::memory_order_acquire)
                ? readIndex.load(std::memory_order_acquire) + capacity : cursor;
            narrowest = minimumGain = 1;
            return cursor != limit;
        }

        void push(Stereo scene, Stereo output, float width, float gain) noexcept
        {
            if (cursor == limit)
                return;
            data[cursor++ % capacity] = { scene, output };
            narrowest = std::min(narrowest, width);
            minimumGain = std::min(minimumGain, gain);
        }

        void publish() noexcept
        {
            // Conserva il massimo intervento fino alla prossima lettura.
            hold(widthFloor, narrowest);
            hold(gainFloor, minimumGain);
            writeIndex.store(cursor, std::memory_order_release);
        }

        template<class Consumer>
        unsigned drain(Consumer&& consume)
        {
            const auto begin = readIndex.load(std::memory_order_relaxed);
            const auto end = writeIndex.load(std::memory_order_acquire);
            for (auto i = begin; i != end; ++i)
                consume(data[i % capacity]);
            readIndex.store(end, std::memory_order_release);
            return end - begin;
        }

        std::atomic<float> widthFloor { 1 }, gainFloor { 1 }, sampleRate { 48000 };
        std::atomic<float> orbitTurns { 0 };
        std::array<std::atomic<float>, 3 * (1 + maxCopies)> scenePosition {};
        std::array<std::atomic<float>, 1 + maxCopies> sceneDistance {};

    private:
        static void hold(std::atomic<float>& value, float v) noexcept
        {
            // Il solo altro scrittore riporta il valore a 1.
            if (v < value.load(std::memory_order_relaxed))
                value.store(v, std::memory_order_relaxed);
        }
        std::array<Sample, capacity> data {};
        std::atomic<unsigned> writeIndex { 0 }, readIndex { 0 };
        std::atomic<bool> open { false };
        unsigned cursor = 0, limit = 0;
        float narrowest = 1, minimumGain = 1;
    };
}
