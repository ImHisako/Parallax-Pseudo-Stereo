#pragma once

#include "Source/PluginProcessor.h"

namespace parallax::voicemeeter
{
    enum class Bus { b1, b2 };

    inline Patch voice(const Bank& bank)
    {
        auto patch = bank.factory(0);
        patch[fullAutoPan] = 1;
        patch[panDepth] = patch[mix] = 100;
        patch[rate] = 0.25f;
        patch[outputGain] = -6.1f;
        return patch;
    }

    // Equalizer APO sceglie il bus. Il VST2 riceve solo la coppia L/R.
    // Il filtro salva lo stesso blocco di stato usato da effGetChunk/effSetChunk.
    // Chiamare solo dall'editor o durante la generazione dei profili.
    inline juce::String filter(Bus bus, ParallaxProcessor& processor)
    {
        juce::MemoryBlock state;
        processor.getStateInformation(state);
        const auto data = juce::Base64::toBase64(state.getData(), state.getSize());
        juce::String text;
        text << "Device: Voicemeeter Out " << (bus == Bus::b1 ? "B1" : "B2") << "\r\n"
             << "Stage: capture\r\n"
             << "If: inputChannelCount >= 2 and outputChannelCount >= 2\r\n"
             << "Channel: L R\r\n"
             << "VSTPlugin: Library Parallax.dll ChunkData " << data << "\r\n"
             << "Channel: all\r\n"
             << "EndIf:\r\n";
        return text;
    }
}
