#include "Source/PluginProcessor.h"
#include "GUI/PluginEditor.h"
#include <vst.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>

namespace
{
    // Il formato legacy usa buffer separati. Le due uscite JUCE lavorano
    // su memoria preallocata anche quando l'host riutilizza gli ingressi.
    class Vst2Instance final : private juce::AudioProcessorListener, private juce::AudioPlayHead,
                               private juce::ComponentListener
    {
    public:
        explicit Vst2Instance(vst_host_callback callback) : host(callback)
        {
            constexpr int hasEditor = 1;
            constexpr int canReplacing = 1 << 4;
            constexpr int programChunks = 1 << 5;
            effect.magic_number = VST_MAGICNUMBER;
            effect.control = dispatch;
            effect.process = render<true>;
            effect.process_float = render<false>;
            effect.get_parameter = getParameter;
            effect.set_parameter = setParameter;
            effect.num_programs = processor.getNumPrograms();
            effect.num_params = processor.getParameters().size();
            effect.num_inputs = 2;
            effect.num_outputs = 2;
            effect.flags = hasEditor | canReplacing | programChunks;
            effect.delay = processor.getLatencySamples();
            effect.effect_internal = this;
            effect.unique_id = JucePlugin_PluginCode;
            effect.version = JucePlugin_VersionCode;
            processor.setPlayHead(this);
            processor.addListener(this);
        }

        ~Vst2Instance() override
        {
            if (editor) editor->removeComponentListener(this);
            processor.removeListener(this);
            processor.setPlayHead(nullptr);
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
        std::atomic<bool> bypassed { false };
        vst_host_callback host;
        juce::MemoryBlock chunk;
        inline static thread_local const Vst2Instance* receiving = nullptr;

        void componentMovedOrResized(juce::Component& c, bool, bool resized) override
        {
            if (resized && c.isShowing())
                host(&effect, VST_HOST_OPCODE_0F, c.getWidth(), c.getHeight(), nullptr, 0.0f);
        }

        static float getParameter(vst_effect* fx, uint32_t index) noexcept
        {
            auto& p = static_cast<Vst2Instance*>(fx->effect_internal)->processor;
            if (index >= static_cast<uint32_t>(fx->num_params))
                return 0.0f;
            return p.getParameters()[int(index)]->getValue();
        }

        static void setParameter(vst_effect* fx, uint32_t index, float value) noexcept
        {
            if (index >= static_cast<uint32_t>(fx->num_params) || ! std::isfinite(value))
                return;
            auto* self = static_cast<Vst2Instance*>(fx->effect_internal);
            // Aggiorna anche gli attachment JUCE senza rimandare il dato allo stesso host.
            juce::ScopedValueSetter<const Vst2Instance*> guard(receiving, self);
            self->processor.getParameters()[int(index)]->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, value));
        }

        void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails&) override {}

        void audioProcessorParameterChanged(juce::AudioProcessor*, int index, float value) override
        {
            if (receiving != this)
                host(&effect, VST_HOST_OPCODE_00, index, 0, nullptr, value); // automate
        }

        void audioProcessorParameterChangeGestureBegin(juce::AudioProcessor*, int index) override
        {
            host(&effect, VST_HOST_OPCODE_2B, index, 0, nullptr, 0.0f);
        }

        void audioProcessorParameterChangeGestureEnd(juce::AudioProcessor*, int index) override
        {
            host(&effect, VST_HOST_OPCODE_2C, index, 0, nullptr, 0.0f);
        }

        juce::Optional<PositionInfo> getPosition() const override
        {
            // Layout VstTimeInfo x64, audioMasterGetTime restituisce memoria dell'host.
            struct TimeInfo
            {
                double samples, sampleRate, nanos, ppq, tempo, bar, start, end;
                int32_t numerator, denominator, smpteOffset, smpteRate, clock, flags;
            };
            constexpr int tempoValid = 1 << 10;
            const auto address = host(const_cast<vst_effect*>(&effect), VST_HOST_OPCODE_07,
                                      0, tempoValid, nullptr, 0.0f);
            if (! address)
                return {};
            TimeInfo info {};
            std::memcpy(&info, reinterpret_cast<const void*>(address), sizeof(info));
            PositionInfo result;
            if ((info.flags & tempoValid) != 0)
                result.setBpm(info.tempo);
            return result;
        }

        void prepare()
        {
            scratch.setSize(2, blockSize);
            processor.setRateAndBufferSizeDetails(sampleRate, blockSize);
            processor.prepareToPlay(sampleRate, blockSize);
            effect.delay = processor.getLatencySamples();
        }

        static intptr_t dispatch(vst_effect* fx, VST_EFFECT_OPCODE opcode, int32_t index,
                                 intptr_t value, void* data, float option) noexcept
        {
            auto* self = static_cast<Vst2Instance*>(fx->effect_internal);
            try
            {
                switch (opcode)
                {
                    case VST_EFFECT_OPCODE_CREATE: return 1;
                    case VST_EFFECT_OPCODE_02: // effSetProgram
                    {
                        if (value < 0 || value >= fx->num_programs) return 0;
                        juce::ScopedValueSetter<const Vst2Instance*> guard(receiving, self);
                        self->processor.setCurrentProgram(int(value));
                        return 1;
                    }
                    case VST_EFFECT_OPCODE_03: return self->processor.getCurrentProgram();
                    case VST_EFFECT_OPCODE_05: // effGetProgramName
                    case VST_EFFECT_OPCODE_1D: // effGetProgramNameIndexed
                    {
                        const int i = opcode == VST_EFFECT_OPCODE_05 ? self->processor.getCurrentProgram() : index;
                        if (! data || i < 0 || i >= fx->num_programs) return 0;
                        self->processor.getProgramName(i).copyToUTF8(static_cast<char*>(data), 24);
                        return 1;
                    }
                    case VST_EFFECT_OPCODE_DESTROY:
                        delete self;
                        return 1;
                    case VST_EFFECT_OPCODE_PARAM_ISAUTOMATABLE:
                        return index >= 0 && index < fx->num_params
                            && self->processor.getParameters()[index]->isAutomatable();
                    case VST_EFFECT_OPCODE_PARAM_GETNAME:
                    case VST_EFFECT_OPCODE_PARAM_GETLABEL:
                    case VST_EFFECT_OPCODE_PARAM_GETVALUE:
                    {
                        if (! data || index < 0 || index >= fx->num_params)
                            return 0;
                        const auto& d = parallax::definitions[static_cast<size_t>(index)];
                        auto* parameter = self->processor.getParameters()[index];
                        const auto text = opcode == VST_EFFECT_OPCODE_PARAM_GETVALUE
                            ? parameter->getCurrentValueAsText()
                            : juce::String(opcode == VST_EFFECT_OPCODE_PARAM_GETNAME ? d.shortName : d.unit);
                        text.copyToUTF8(static_cast<char*>(data), 8);
                        return 1;
                    }
                    case VST_EFFECT_OPCODE_17: // effGetChunk
                        if (! data)
                            return 0;
                        self->processor.getStateInformation(self->chunk);
                        *static_cast<void**>(data) = self->chunk.getData();
                        return static_cast<intptr_t>(self->chunk.getSize());
                    case VST_EFFECT_OPCODE_18: // effSetChunk
                    {
                        if (value <= 0 || value > 65536)
                            return 0;
                        juce::ScopedValueSetter<const Vst2Instance*> guard(receiving, self);
                        return parallax::restoreState(self->processor.parameters, data, int(value));
                    }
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
                    case VST_EFFECT_OPCODE_BYPASS:
                        self->bypassed.store(value != 0, std::memory_order_relaxed);
                        return 1;
                    case VST_EFFECT_OPCODE_TAIL_SAMPLES:
                        return static_cast<intptr_t>(self->sampleRate * self->processor.getTailLengthSeconds());
                    case VST_EFFECT_OPCODE_WINDOW_GETRECT:
                    case VST_EFFECT_OPCODE_WINDOW_CREATE:
                        if (data == nullptr)
                            return 0;
                        if (! self->editor)
                        {
                            self->editor.reset(self->processor.createEditor());
                            if (auto* panel = dynamic_cast<ParallaxEditor*>(self->editor.get()))
                                panel->enableVoicemeeter();
                            self->editor->addComponentListener(self);
                        }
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
                        if (self->editor) self->editor->removeComponentListener(self);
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
                if (self.bypassed.load(std::memory_order_relaxed))
                    self.processor.processBlockBypassed(block, self.midi);
                else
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
        return &(new Vst2Instance(host))->effect;
    }
    catch (...)
    {
        return nullptr;
    }
}
