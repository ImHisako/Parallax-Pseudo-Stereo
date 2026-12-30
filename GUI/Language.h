#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace parallax::ui
{
    enum class Language { italian = 1, english };

    struct Strings
    {
        Language language = Language::italian;

        juce::String operator()(const char* italian, const char* english) const
        {
            return juce::String::fromUTF8(language == Language::english ? english : italian);
        }
    };

    // Solo sul message thread. La lingua non fa parte dei parametri della DAW
    // e non modifica il traduttore globale di JUCE nell'host.
    class LanguagePreference
    {
    public:
        struct Listener
        {
            virtual ~Listener() = default;
            virtual void languageChanged(Language) = 0;
        };

        explicit LanguagePreference(juce::File path) : file(std::move(path))
        {
            if (file.getSize() <= 16 && file.loadFileAsString().trim() == "en")
                current = Language::english;
        }

        static LanguagePreference& shared()
        {
            static LanguagePreference preference(
                juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                    .getChildFile("Parallax").getChildFile("language.txt"));
            return preference;
        }

        Language get() const noexcept { return current; }
        void addListener(Listener& l) { listeners.add(&l); }
        void removeListener(Listener& l) { listeners.remove(&l); }

        bool select(Language next)
        {
            if (current == next) return true;
            current = next;
            const bool saved = file.getParentDirectory().createDirectory().wasOk()
                               && file.replaceWithText(next == Language::english ? "en" : "it");
            listeners.call([next](Listener& l) { l.languageChanged(next); });
            return saved;
        }

    private:
        const juce::File file;
        Language current = Language::italian;
        juce::ListenerList<Listener> listeners;
    };
}
