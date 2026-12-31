#include "Source/MicStream.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <new>
#include <stdexcept>
#if defined(_WIN32)
 #include <malloc.h>
#endif
#if defined(PARALLAX_WRAP_RT)
 #include <pthread.h>
#endif

namespace audit
{
    // Scrittori sul solo thread sotto esame. Nessun log o contenitore
    // dinamico negli hook. Il confronto con zero avviene fuori dal callback.
    thread_local bool active = false;
    thread_local unsigned long allocations = 0, releases = 0, locks = 0;
    void allocated() noexcept { if (active) ++allocations; }
    void released() noexcept { if (active) ++releases; }
    void entered() noexcept { if (active) ++locks; }
    void clear() noexcept { allocations = releases = locks = 0; }
}

void* operator new(std::size_t n)
{
    audit::allocated();
    if (auto* ptr = std::malloc(n == 0 ? 1 : n)) return ptr;
    throw std::bad_alloc();
}

void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete(void* ptr) noexcept { audit::released(); std::free(ptr); }
void operator delete[](void* ptr) noexcept { ::operator delete(ptr); }
void operator delete(void* ptr, std::size_t) noexcept { ::operator delete(ptr); }
void operator delete[](void* ptr, std::size_t) noexcept { ::operator delete(ptr); }

void* operator new(std::size_t n, std::align_val_t requested)
{
    audit::allocated();
    const auto alignment = static_cast<std::size_t>(requested);
    const auto size = n == 0 ? 1 : n;
   #if defined(_WIN32)
    if (auto* ptr = _aligned_malloc(size, alignment)) return ptr;
   #else
    void* ptr = nullptr;
    if (posix_memalign(&ptr, alignment, size) == 0) return ptr;
   #endif
    throw std::bad_alloc();
}

void* operator new[](std::size_t n, std::align_val_t a) { return ::operator new(n, a); }
void operator delete(void* ptr, std::align_val_t) noexcept
{
    audit::released();
   #if defined(_WIN32)
    _aligned_free(ptr);
   #else
    std::free(ptr);
   #endif
}
void operator delete[](void* ptr, std::align_val_t a) noexcept { ::operator delete(ptr, a); }
void operator delete(void* ptr, std::size_t, std::align_val_t a) noexcept { ::operator delete(ptr, a); }
void operator delete[](void* ptr, std::size_t, std::align_val_t a) noexcept { ::operator delete(ptr, a); }

#if defined(PARALLAX_WRAP_RT)
extern "C"
{
    void* __real_malloc(size_t);
    void* __real_calloc(size_t, size_t);
    void* __real_realloc(void*, size_t);
    void* __real_aligned_alloc(size_t, size_t);
    int __real_posix_memalign(void**, size_t, size_t);
    void __real_free(void*);
    void* __wrap_malloc(size_t n) { audit::allocated(); return __real_malloc(n); }
    void* __wrap_calloc(size_t n, size_t s) { audit::allocated(); return __real_calloc(n, s); }
    void* __wrap_realloc(void* ptr, size_t s) { audit::allocated(); return __real_realloc(ptr, s); }
    void* __wrap_aligned_alloc(size_t a, size_t n) { audit::allocated(); return __real_aligned_alloc(a, n); }
    int __wrap_posix_memalign(void** ptr, size_t a, size_t n)
    {
        audit::allocated();
        return __real_posix_memalign(ptr, a, n);
    }
    void __wrap_free(void* ptr) { audit::released(); __real_free(ptr); }
    int __real_pthread_mutex_lock(pthread_mutex_t*);
    int __real_pthread_mutex_trylock(pthread_mutex_t*);
    int __real_pthread_rwlock_rdlock(pthread_rwlock_t*);
    int __real_pthread_rwlock_wrlock(pthread_rwlock_t*);
    int __wrap_pthread_mutex_lock(pthread_mutex_t* m) { audit::entered(); return __real_pthread_mutex_lock(m); }
    int __wrap_pthread_mutex_trylock(pthread_mutex_t* m) { audit::entered(); return __real_pthread_mutex_trylock(m); }
    int __wrap_pthread_rwlock_rdlock(pthread_rwlock_t* m) { audit::entered(); return __real_pthread_rwlock_rdlock(m); }
    int __wrap_pthread_rwlock_wrlock(pthread_rwlock_t* m) { audit::entered(); return __real_pthread_rwlock_wrlock(m); }
}
#endif

namespace
{
    void require(bool ok, const char* message)
    {
        if (! ok) throw std::runtime_error(message);
    }

    void validateHooks()
    {
        audit::active = true;
        void* (*volatile allocate)(std::size_t) = ::operator new;
        void (*volatile release)(void*) noexcept = ::operator delete;
        void* p = allocate(128);
        release(p);
       #if defined(PARALLAX_WRAP_RT)
        pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
        pthread_mutex_lock(&lock);
        pthread_mutex_unlock(&lock);
        pthread_mutex_destroy(&lock);
       #endif
        audit::active = false;
        require(audit::allocations && audit::releases, "Intercettazione new/delete inattiva");
       #if defined(PARALLAX_WRAP_RT)
        require(audit::locks > 0, "Intercettazione pthread inattiva");
       #endif
        audit::clear();
    }

    class PlayHead final : public juce::AudioPlayHead
    {
    public:
        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo info;
            info.setBpm(120.0);
            return info;
        }
    };

    void render(ParallaxProcessor& instance, juce::AudioBuffer<float>& audio, bool bypass)
    {
        juce::MidiBuffer midi;
        audit::active = true;
        if (bypass) instance.processBlockBypassed(audio, midi);
        else instance.processBlock(audio, midi);
        audit::active = false;
        if (audit::allocations || audit::releases || audit::locks)
        {
            std::cerr << "new/malloc " << audit::allocations << " delete/free " << audit::releases
                      << " pthread " << audit::locks << " bypass " << bypass << '\n';
            throw std::runtime_error("Operazione inattesa nel callback audio");
        }
    }

    void checkBridge()
    {
        parallax::MicStream mic;
        require(mic.prepare(128, parallax::MicStream::Mode::bridge), "Preparazione Bridge");
        float input[1024] { 0.75f }, left[1024] {}, right[1024] {};
        float* output[] = { left, right };
        for (int frames : { 1, 31, 128, 480, 1024 })
        {
            audit::active = true;
            mic.render(input, output, frames);
            audit::active = false;
            require(! audit::allocations && ! audit::releases && ! audit::locks,
                    "Operazione inattesa in Bridge");
            require(left[0] == input[0] && right[0] == input[0] && mic.takeBridgePeak() == input[0],
                    "Impulso o livello Bridge errato");
        }
    }

    void check(int inputs, int rate)
    {
        PlayHead tempo;
        ParallaxProcessor instance;
        instance.setPlayHead(&tempo);
        auto layout = instance.getBusesLayout();
        layout.inputBuses.set(0, juce::AudioChannelSet::canonicalChannelSet(inputs));
        require(instance.setBusesLayout(layout), "Layout canali");
        for (int size : { 1, 31, 128, 512, 2048 })
        {
            instance.setRateAndBufferSizeDetails(rate, size);
            instance.setCurrentProgram(4);
            instance.prepareToPlay(rate, size);
            require(instance.getLatencySamples() == 0, "Latenza dichiarata");
            juce::AudioBuffer<float> audio(2, size);
            audio.clear();
            audio.setSample(0, 0, 0.25f);
            if (inputs == 2) audio.setSample(1, 0, 0.25f);
            render(instance, audio, false);
            for (int i = 0; i < size; ++i)
            {
                const auto centre = 0.5f * (audio.getSample(0, i) + audio.getSample(1, i));
                require(std::abs(centre - (i == 0 ? 0.25f : 0.0f)) < 1.e-6f, "Ritardo sul percorso diretto");
            }
        }

        // Anche la prima chiamata dopo prepare è inclusa. L'editor che non
        // consuma i dati simula una GUI in ritardo, fino a saturare la FIFO.
        for (int pass = 0; pass < 2; ++pass)
        {
            instance.prepareToPlay(rate, 128);
            if (pass) instance.meters().start();
            for (int k = 0; k < 120; ++k)
            {
                if (k % 17 == 8)
                {
                    audit::active = true;
                    instance.reset();
                    audit::active = false;
                    require(! audit::allocations && ! audit::releases && ! audit::locks,
                            "Operazione inattesa durante il reset");
                }
                if (k % 15 == 0)
                {
                    instance.setCurrentProgram(k / 15);
                    instance.calibration.start();
                }
                if (k % 15 == 1)
                    for (auto id : { "artifactGuard", "neuralStereo", "autoMode", "liveMode",
                                     "referenceMatch", "referenceTilt" })
                        instance.parameters.getParameter(id)->setValueNotifyingHost(1.0f);
                if (k % 15 == 2)
                    for (auto id : { "sceneOn", "voiceMotion", "objectEngine", "smartGuard", "doppler", "objAPitch",
                                     "rotationMode", "rotationDirection", "rotationAccel", "multiMode", "multiCount", "objHPitch", "objHTilt" })
                        instance.parameters.getParameter(id)->setValueNotifyingHost(1.0f);
                if (k % 15 == 4)
                    instance.parameters.getParameter("fullAutoPan")->setValueNotifyingHost(1.0f);
                if (k % 15 == 6)
                    instance.parameters.getParameter("spatialMode")->setValueNotifyingHost(0.25f * (1 + k / 15 % 4));
                if (k % 15 == 7)
                {
                    instance.parameters.getParameter("voicePan")->setValueNotifyingHost(k % 2 == 0 ? 1.0f : 0.0f);
                    instance.parameters.getParameter("fixedPan")->setValueNotifyingHost(1.0f);
                }
                for (int n : { 0, 1, 17, 128, 257, 1024 })
                {
                    juce::AudioBuffer<float> audio(2, n);
                    for (int i = 0; i < n; ++i)
                    {
                        const float x = 0.15f * std::sin(i * 0.171f);
                        audio.setSample(0, i, x);
                        audio.setSample(1, i, i % 2 == 0 ? x : -x);
                    }
                    render(instance, audio, k % 15 >= 10);
                    for (int i = 0; i < n; ++i)
                        require(std::isfinite(audio.getSample(0, i)) && std::isfinite(audio.getSample(1, i)),
                                "Campione non finito");
                }
            }
            instance.meters().stop();
        }
        instance.setPlayHead(nullptr);
    }

    void speakerBuses()
    {
        ParallaxProcessor plugin;
        for (auto set : { juce::AudioChannelSet::create5point1(), juce::AudioChannelSet::create7point1point2() })
        {
            auto layout = plugin.getBusesLayout();
            layout.outputBuses.set(0, set);
            require(plugin.setBusesLayout(layout), "Layout immersivo");
            plugin.prepareToPlay(48000, 128);
            for (int n : { 1, 128, 511, 1024, 17 })
            {
                juce::AudioBuffer<float> block(set.size(), n);
                block.clear();
                block.setSample(0, 0, 0.25f);
                render(plugin, block, false);
                render(plugin, block, true);
            }
            plugin.releaseResources();
        }
    }

    void ambisonicBuses()
    {
        ParallaxProcessor plugin;
        const auto foa = juce::AudioChannelSet::ambisonic(1);
        const auto pair = juce::AudioChannelSet::stereo();
        for (bool encode : { true, false })
        {
            auto layout = plugin.getBusesLayout();
            layout.inputBuses.set(0, encode ? pair : foa);
            layout.outputBuses.set(0, encode ? foa : pair);
            require(plugin.setBusesLayout(layout), "Layout Ambisonics");
            plugin.parameters.getParameter("spatialMode")->setValueNotifyingHost(0.75f);
            plugin.setRateAndBufferSizeDetails(48000, 128);
            plugin.prepareToPlay(48000, 128);
            plugin.meters().start();
            for (int n : { 1, 128, 511, 1024, 17 })
            {
                juce::AudioBuffer<float> block(4, n);
                block.clear();
                block.setSample(0, 0, 0.25f);
                render(plugin, block, false);
                render(plugin, block, true);
            }
            plugin.meters().stop();
            plugin.releaseResources();
        }
    }
}

int main()
{
    try
    {
        juce::ScopedJuceInitialiser_GUI gui;
        validateHooks();
        ambisonicBuses();
        speakerBuses();
        checkBridge();
        for (int rate : { 44100, 48000, 96000 })
            for (int channels : { 1, 2 })
                check(channels, rate);
        std::cout << "Callback senza allocazioni intercettate, impulso sul primo campione\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
