#include "Performance.h"
#include <cmath>

namespace parallax
{
    Performance::~Performance()
    {
        selectMidi({});
        listen(0);
    }

    bool Performance::selectMidi(const juce::String& identifier)
    {
        stopTimer();
        if (midi) midi->stop();
        midi.reset();
        fifo.reset();
        if (identifier.isEmpty()) return true;
        midi = juce::MidiInput::openDevice(identifier, this);
        if (! midi) return false;
        startTimer(8);
        midi->start();
        return true;
    }

    void Performance::enqueueMidi(const juce::MidiMessage& message) noexcept
    {
        if (! message.isController() && ! message.isProgramChange()) return;
        const auto write = fifo.write(1);
        if (write.blockSize1 == 0) return;
        queue[size_t(write.startIndex1)] = message.isProgramChange()
            ? Command { -1, message.getProgramChangeNumber() }
            : Command { message.getControllerNumber(), message.getControllerValue() };
    }

    void Performance::dispatchMidi()
    {
        const auto read = fifo.read(fifo.getNumReady());
        read.forEach([this](int i)
        {
            const auto cmd = queue[size_t(i)];
            if (cmd.cc < 0) { recall(cmd.value); return; }
            constexpr int cc[] { 1, 7, 11, 16, 17, 18, 19, 20, 21, 22 };
            constexpr Key keys[] { motion, outputGain, mix, width, rate, depth, azimuth, elevation, spatialMode, panDepth };
            for (size_t j = 0; j < std::size(keys); ++j)
                if (cc[j] == cmd.cc) set(keys[j], float(cmd.value) / 127);
        });
    }

    bool Performance::listen(int portNumber)
    {
        if (portNumber < 0 || portNumber > 65535) return false;
        if (portNumber == port()) return true;
        if (receiver)
        {
            receiver->removeListener(this);
            receiver->disconnect();
            receiver.reset();
            socket.reset();
        }
        if (portNumber == 0) return true;
        auto udp = std::make_unique<juce::DatagramSocket>(false);
        if (! udp->bindToPort(portNumber, "127.0.0.1")) return false;
        auto osc = std::make_unique<juce::OSCReceiver>();
        if (! osc->connectToSocket(*udp)) return false;
        socket = std::move(udp);
        receiver = std::move(osc);
        receiver->addListener(this);
        return true;
    }

    bool Performance::dispatchOsc(const juce::OSCMessage& msg)
    {
        if (msg.size() != 1) return false;
        const auto path = msg.getAddressPattern().toString();
        if (path == "/parallax/scene")
            return msg[0].isInt32() && msg[0].getInt32() >= 1 && recall(msg[0].getInt32() - 1);
        if (! msg[0].isFloat32()) return false;
        const float value = msg[0].getFloat32();
        if (! std::isfinite(value) || value < 0 || value > 1) return false;
        for (int i = 0; i < count; ++i)
            if (path == juce::String("/parallax/") + definitions[size_t(i)].id)
            {
                set(Key(i), value);
                return true;
            }
        return false;
    }

    void Performance::set(Key key, float normalized)
    {
        auto patch = bank.capture();
        const auto& d = definitions[key];
        const float v = d.low + normalized * (d.high - d.low);
        patch[key] = std::clamp(std::round(v / d.step) * d.step, d.low, d.high);
        bank.apply(patch, true);
    }

    bool Performance::connectFolder(const juce::File& dir)
    {
        if (dir == juce::File()) { cloud.reset(); return true; }
        auto next = std::make_unique<SyncedScenes>(dir);
        if (! next->start()) return false;
        cloud = std::move(next);
        return true;
    }

    SyncedScenes::Scene Performance::scene(int slot) const
    {
        if (! juce::isPositiveAndBelow(slot, SyncedScenes::slots)) return {};
        return cloud ? cloud->read(slot) : local[size_t(slot)];
    }

    bool Performance::store(int slot)
    {
        if (! juce::isPositiveAndBelow(slot, SyncedScenes::slots)) return false;
        if (cloud) return cloud->store(slot, bank.capture());
        local[size_t(slot)] = bank.capture();
        return true;
    }

    bool Performance::recall(int slot)
    {
        const auto patch = scene(slot);
        if (! patch) return false;
        bank.apply(*patch, true);
        return true;
    }
}
