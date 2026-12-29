#pragma once
#include "Presets/Bank.h"
#include <deque>

namespace parallax
{
    // Cronologia per slot. Le modifiche esterne della DAW non sono gesti dell'editor.
    class EditSession final : private juce::AudioProcessorListener
    {
    public:
        EditSession(juce::AudioProcessor& owner, Bank& b) : processor(owner), bank(b)
        {
            slots[0].saved = slots[1].saved = bank.capture();
            processor.addListener(this);
        }
        ~EditSession() override { processor.removeListener(this); }

        void begin()
        {
            if (depth++ == 0)
                before = bank.capture();
        }
        void end()
        {
            if (depth <= 0 || --depth != 0) return;
            if (before == bank.capture()) return;
            auto& current = slots[selected];
            if (current.undo.size() == 100) current.undo.pop_front();
            current.undo.push_back(before);
            current.redo.clear();
        }
        void apply(const Patch& patch)
        {
            begin();
            bank.apply(patch, true);
            end();
        }
        void select(int slot)
        {
            if (slot == selected || (slot != 0 && slot != 1)) return;
            slots[selected].saved = bank.capture();
            selected = slot;
            restore(slots[slot].saved);
        }
        int active() const noexcept { return selected; }
        void copy()
        {
            auto& dest = slots[1 - selected];
            dest.saved = bank.capture();
            dest.undo.clear();
            dest.redo.clear();
        }
        bool canUndo() const { return ! slots[selected].undo.empty(); }
        bool canRedo() const { return ! slots[selected].redo.empty(); }
        void undo() { transfer(slots[selected].undo, slots[selected].redo); }
        void redo() { transfer(slots[selected].redo, slots[selected].undo); }

    private:
        struct Slot { Patch saved; std::deque<Patch> undo, redo; };
        void transfer(std::deque<Patch>& src, std::deque<Patch>& dest)
        {
            if (src.empty() || depth != 0) return;
            dest.push_back(bank.capture());
            restore(src.back());
            src.pop_back();
        }
        void restore(const Patch& patch)
        {
            juce::ScopedValueSetter<bool> guard(replaying, true);
            bank.apply(patch, true);
        }
        static bool onGuiThread()
        {
            const auto* manager = juce::MessageManager::getInstanceWithoutCreating();
            return manager && manager->isThisTheMessageThread();
        }
        void audioProcessorParameterChangeGestureBegin(juce::AudioProcessor*, int) override
        {
            if (onGuiThread() && ! replaying) begin();
        }
        void audioProcessorParameterChangeGestureEnd(juce::AudioProcessor*, int) override
        {
            if (onGuiThread() && ! replaying) end();
        }
        void audioProcessorParameterChanged(juce::AudioProcessor*, int, float) override {}
        void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails&) override {}

        juce::AudioProcessor& processor;
        Bank& bank;
        std::array<Slot, 2> slots;
        Patch before {};
        int selected = 0, depth = 0;
        bool replaying = false;
    };
}
