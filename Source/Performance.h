#pragma once
#include "Presets/SyncedScenes.h"
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_osc/juce_osc.h>

namespace parallax
{
    // Connessioni solo su richiesta. Il processore possiede il controller,
    // così il timer MIDI e i messaggi OSC funzionano anche senza editor.
    class Performance final : private juce::Timer, private juce::MidiInputCallback,
                              private juce::OSCReceiver::Listener<juce::OSCReceiver::MessageLoopCallback>
    {
    public:
        explicit Performance(Bank& b) : bank(b) {}
        ~Performance() override;

        bool selectMidi(const juce::String& identifier);
        juce::String midiId() const { return midi ? midi->getIdentifier() : juce::String(); }
        juce::String midiName() const { return midi ? midi->getName() : juce::String(); }
        bool listen(int port);
        int port() const { return socket ? socket->getBoundPort() : 0; }
        bool connectFolder(const juce::File&);
        bool syncing() const { return cloud != nullptr; }
        SyncedScenes::Status status() const
        {
            return cloud ? cloud->status() : SyncedScenes::Status { SyncedScenes::State::local };
        }

        bool store(int slot);
        bool recall(int slot);
        bool hasScene(int slot) const { return scene(slot).has_value(); }

        void enqueueMidi(const juce::MidiMessage&) noexcept;
        void dispatchMidi();
        bool dispatchOsc(const juce::OSCMessage&);

    private:
        SyncedScenes::Scene scene(int slot) const;
        void handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& msg) override { enqueueMidi(msg); }
        void oscMessageReceived(const juce::OSCMessage& msg) override { dispatchOsc(msg); }
        void timerCallback() override { dispatchMidi(); }
        void set(Key, float normalized);

        Bank& bank;
        std::array<SyncedScenes::Scene, SyncedScenes::slots> local {};
        std::unique_ptr<SyncedScenes> cloud;
        std::unique_ptr<juce::DatagramSocket> socket;
        std::unique_ptr<juce::OSCReceiver> receiver;
        struct Command { int cc, value; };
        std::array<Command, 256> queue {};
        juce::AbstractFifo fifo { int(queue.size()) };
        std::unique_ptr<juce::MidiInput> midi;
    };
}
