#include "Source/PluginProcessor.h"
#include <vst.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>

namespace
{
    // Il formato legacy usa buffer separati. Le due uscite JUCE lavorano
    // su memoria preallocata anche quando l'host riutilizza gli ingressi.
    class Vst2Instance
    {
    public:
        Vst2Instance()
        {
            constexpr int hasEditor = 1;
            constexpr int canReplacing = 1 << 4;
            effect.magic_number = VST_MAGICNUMBER;
            effect.control = dispatch;
            effect.process = render<true>;
            effect.process_float = render<false>;
            effect.get_parameter = [](vst_effect*, uint32_t) { return 0.0f; };
            effect.set_parameter = [](vst_effect*, uint32_t, float) {};
            effect.num_programs = processor.getNumPrograms();
            effect.num_inputs = 2;
            effect.num_outputs = 2;
            effect.flags = hasEditor | canReplacing;
            effect.delay = processor.getLatencySamples();
            effect.effect_internal = this;
            effect.unique_id = JucePlugin_PluginCode;
            effect.version = JucePlugin_VersionCode;
        }

        vst_effect effect {};

    private:
        juce::ScopedJuceInitialiser_GUI gui;
        ParallaxProcessor processor;
        std::unique_ptr<juce::AudioProcessorEditor> editor;
        vst_rect bounds {};
        double sampleRate = 44100.0;
        int blockSize = 512;
        juce::AudioBuffer<float> scratch { 2, 512 };
        juce::MidiBuffer midi;

        void prepare()
        {
            scratch.setSize(2, blockSize);
            processor.setRateAndBufferSizeDetails(sampleRate, blockSize);
            processor.prepareToPlay(sampleRate, blockSize);
            effect.delay = processor.getLatencySamples();
        }

        static intptr_t dispatch(vst_effect* fx, VST_EFFECT_OPCODE opcode, int32_t,
                                 intptr_t value, void* data, float option) noexcept
        {
            auto* self = static_cast<Vst2Instance*>(fx->effect_internal);
            try
            {
                switch (opcode)
                {
                    case VST_EFFECT_OPCODE_CREATE: return 1;
                    case VST_EFFECT_OPCODE_DESTROY:
                        delete self;
                        return 1;
                    case VST_EFFECT_OPCODE_SET_SAMPLE_RATE:
                        if (option <= 0.0f || ! std::isfinite(option))
                            return 0;
                        self->sampleRate = option;
                        return 1;
                    case VST_EFFECT_OPCODE_SET_BLOCK_SIZE:
                        if (value <= 0)
                            return 0;
                        self->blockSize = static_cast<int>(std::min<intptr_t>(value, 65536));
                        return 1;
                    case VST_EFFECT_OPCODE_SUSPEND:
                        if (value != 0)
                            self->prepare();
                        else
                            self->processor.releaseResources();
                        return 1;
                    case VST_EFFECT_OPCODE_WINDOW_GETRECT:
                    case VST_EFFECT_OPCODE_WINDOW_CREATE:
                        if (data == nullptr)
                            return 0;
                        if (! self->editor)
                            self->editor.reset(self->processor.createEditor());
                        if (opcode == VST_EFFECT_OPCODE_WINDOW_GETRECT)
                        {
                            self->bounds.bottom = static_cast<int16_t>(self->editor->getHeight());
                            self->bounds.right = static_cast<int16_t>(self->editor->getWidth());
                            *static_cast<vst_rect**>(data) = &self->bounds;
                        }
                        else
                        {
                            self->editor->addToDesktop(0, data);
                            self->editor->setVisible(true);
                        }
                        return 1;
                    case VST_EFFECT_OPCODE_WINDOW_DESTROY:
                        self->editor.reset();
                        return 1;
                    case VST_EFFECT_OPCODE_EFFECT_CATEGORY: return VST_CATEGORY_01;
                    case VST_EFFECT_OPCODE_VST_VERSION: return VST_VERSION_2_4_0_0;
                    case VST_EFFECT_OPCODE_VENDOR_VERSION: return fx->version;
                    case VST_EFFECT_OPCODE_EFFECT_NAME:
                    case VST_EFFECT_OPCODE_PRODUCT_NAME:
                    case VST_EFFECT_OPCODE_VENDOR_NAME:
                        if (data == nullptr)
                            return 0;
                        if (opcode == VST_EFFECT_OPCODE_VENDOR_NAME)
                            std::memcpy(data, JucePlugin_Manufacturer, sizeof(JucePlugin_Manufacturer));
                        else
                            std::memcpy(data, JucePlugin_Name, sizeof(JucePlugin_Name));
                        return 1;
                    default: return 0;
                }
            }
            catch (...)
            {
                return 0; // Nessuna eccezione può attraversare l'interfaccia C.
            }
        }

        template<bool accumulate>
        static void render(vst_effect* fx, const float* const* inputs, float** outputs,
                           int32_t frames) noexcept
        {
            if (frames <= 0 || ! inputs || ! inputs[0] || ! outputs || ! outputs[0] || ! outputs[1])
                return;

            auto& self = *static_cast<Vst2Instance*>(fx->effect_internal);
            for (int offset = 0; offset < frames;)
            {
                const int count = std::min(frames - offset, self.scratch.getNumSamples());
                juce::AudioBuffer<float> block(self.scratch.getArrayOfWritePointers(), 2, count);
                block.copyFrom(0, 0, inputs[0] + offset, count);
                block.copyFrom(1, 0, (inputs[1] ? inputs[1] : inputs[0]) + offset, count);
                self.midi.clear();
                self.processor.processBlock(block, self.midi);
                for (int ch = 0; ch < 2; ++ch)
                {
                    const auto* src = block.getReadPointer(ch);
                    auto* dest = outputs[ch] + offset;
                    if constexpr (accumulate)
                        juce::FloatVectorOperations::add(dest, src, count);
                    else
                        juce::FloatVectorOperations::copy(dest, src, count);
                }
                offset += count;
            }
        }
    };
}

extern "C" __declspec(dllexport) vst_effect* VSTPluginMain(vst_host_callback host) noexcept
{
    if (host == nullptr)
        return nullptr;
    try
    {
        return &(new Vst2Instance())->effect;
    }
    catch (...)
    {
        return nullptr;
    }
}
