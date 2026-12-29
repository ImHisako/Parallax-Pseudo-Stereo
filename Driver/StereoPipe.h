#pragma once

// Condiviso tra i due pin WaveRT e il test in spazio utente.
// Una sola scheda, un solo pin per direzione. Nessuna attesa nel callback.
#if !defined(_KERNEL_MODE)
 #include <atomic>
#endif

namespace parallax_mic
{
    class Counter
    {
    public:
        unsigned load() noexcept
        {
           #if defined(_KERNEL_MODE)
            return static_cast<unsigned>(InterlockedCompareExchange(&value, 0, 0));
           #else
            return value.load(std::memory_order_acquire);
           #endif
        }

        void store(unsigned next) noexcept
        {
           #if defined(_KERNEL_MODE)
            InterlockedExchange(&value, static_cast<LONG>(next));
           #else
            value.store(next, std::memory_order_release);
           #endif
        }

        void bump() noexcept
        {
           #if defined(_KERNEL_MODE)
            InterlockedIncrement(&value);
           #else
            value.fetch_add(1, std::memory_order_acq_rel);
           #endif
        }

    private:
       #if defined(_KERNEL_MODE)
        volatile LONG value;
       #else
        static_assert(std::atomic<unsigned>::is_always_lock_free);
        std::atomic<unsigned> value { 0 };
       #endif
    };

    // PCM16 L/R a 48 kHz. Inizializzazione statica a zero nel driver.
    struct StereoPipe
    {
        static constexpr unsigned capacity = 4096;
        static constexpr unsigned prime = 384;
        struct Frame { unsigned epoch; unsigned char sample[4]; };
        Frame ring[capacity];
        Counter producer, consumer, generation, render, capture, blocked;
        unsigned readingGeneration;
        bool primed;

        void running(bool input, bool active) noexcept
        {
            auto& flag = input ? capture : render;
            if (active)
            {
                generation.bump();
                flag.store(1);
            }
            else
            {
                flag.store(0);
                generation.bump();
            }
        }

        void protect(bool stop) noexcept
        {
            if (stop) blocked.store(1);
            generation.bump();
            if (! stop) blocked.store(0);
        }

        bool connected() noexcept { return render.load() && capture.load() && !blocked.load(); }

        void discontinuity() noexcept { generation.bump(); }

        void send(const unsigned char* src, unsigned bytes) noexcept
        {
            const unsigned stamp = generation.load();
            if (!connected() || bytes % 4 != 0) return;
            unsigned pos = producer.load();
            const unsigned space = capacity - (pos - consumer.load());
            const unsigned frames = bytes / 4;
            if (frames > space)
            {
                // Il lettore ripartirà con audio nuovo dopo uno sforamento.
                discontinuity();
                return;
            }
            for (unsigned i = 0; i < frames; ++i)
            {
                auto& slot = ring[pos++ % capacity];
                slot.epoch = stamp;
                for (unsigned j = 0; j < 4; ++j) slot.sample[j] = *src++;
            }
            producer.store(pos);
        }

        void receive(unsigned char* dst, unsigned bytes) noexcept
        {
            const auto stamp = generation.load();
            unsigned pos = consumer.load();
            const unsigned end = producer.load();
            if (readingGeneration != stamp)
            {
                primed = false;
                readingGeneration = stamp;
            }
            while (pos != end && ring[pos % capacity].epoch != stamp) ++pos;
            unsigned done = 0;
            if (connected() && bytes % 4 == 0)
            {
                if (end - pos >= prime) primed = true;
                while (primed && done < bytes && pos != end)
                {
                    const auto& slot = ring[pos % capacity];
                    if (slot.epoch != stamp) break;
                    for (unsigned j = 0; j < 4; ++j) dst[done++] = slot.sample[j];
                    ++pos;
                }
            }
            if (stamp != generation.load() || !connected())
            {
                done = 0;
                pos = end;
            }
            if (done < bytes) primed = false;
            while (done < bytes) dst[done++] = 0;
            consumer.store(pos);
        }
    };
}
