#pragma once
#include "Bank.h"
#include <mutex>
#include <optional>

namespace parallax
{
    // Quattro file in una cartella scelta dall'utente, replicata dal client
    // cloud. Il worker non accede mai a parametri, processore o GUI.
    class SyncedScenes final : private juce::Thread
    {
    public:
        static constexpr int slots = 4;
        using Scene = std::optional<Patch>;

        explicit SyncedScenes(juce::File directory)
            : Thread("Parallax preset sync"), folder(std::move(directory)) {}

        ~SyncedScenes() override { stopThread(-1); }
        bool start() { return startThread(); }

        Scene read(int slot) const
        {
            const std::lock_guard<std::mutex> guard(lock);
            return scenes.at(size_t(slot));
        }

        bool store(int slot, const Patch& patch)
        {
            const std::lock_guard<std::mutex> guard(lock);
            if (! ready || pending.at(size_t(slot))) return false;
            pending[size_t(slot)] = patch;
            info = "Salvataggio in corso";
            notify();
            return true;
        }

        juce::String status() const
        {
            const std::lock_guard<std::mutex> guard(lock);
            return info;
        }

    private:
        void run() override
        {
            while (! threadShouldExit())
            {
                sync();
                wait(2000);
            }
            // Una chiusura subito dopo Salva deve completare la scrittura
            // già accettata. Nessun aggiornamento periodico in uscita.
            sync(true);
        }

        void sync(bool finalWrite = false)
        {
            std::array<Scene, slots> requests;
            {
                const std::lock_guard<std::mutex> guard(lock);
                requests.swap(pending);
            }
            juce::String error;
            const bool available = folder.isDirectory();
            for (size_t i = 0; i < slots && available; ++i)
            {
                if (! requests[i] && (finalWrite || threadShouldExit())) continue;
                const auto file = folder.getChildFile("Parallax-Live-" + juce::String(int(i + 1)) + ".xml");
                const bool exists = file.existsAsFile();
                const auto size = file.getSize();
                auto text = exists && size > 0 && size <= 65536 ? file.loadFileAsString() : juce::String();
                Patch patch;
                if (exists && ! Bank::decode(text, patch))
                {
                    error = "XML non valido: " + file.getFileName();
                    continue;
                }

                // Conflitto se una modifica esterna ha preceduto la scrittura.
                // L'utente deve scegliere esplicitamente se salvare di nuovo.
                if (requests[i] && text != previous[i])
                    error = "Conflitto nella scena " + juce::String(int(i + 1));
                else if (requests[i])
                {
                    const auto xml = Bank::encode(*requests[i]);
                    juce::TemporaryFile temp(file);
                    if (! temp.getFile().replaceWithText(xml) || ! temp.overwriteTargetFileWithTemporary())
                    {
                        error = "Scrittura non riuscita";
                        continue;
                    }
                    text = xml;
                    patch = *requests[i];
                }
                previous[i] = text;
                const std::lock_guard<std::mutex> guard(lock);
                scenes[i] = text.isEmpty() ? Scene {} : Scene { patch };
            }
            const std::lock_guard<std::mutex> guard(lock);
            ready = available;
            if (! available) info = "Cartella non disponibile";
            else if (error.isNotEmpty()) info = error;
            else if (info == "Lettura in corso" || info == "Salvataggio in corso" || info == "Cartella non disponibile"
                     || info.startsWith("XML non valido"))
                info = folder.getFileName();
        }

        const juce::File folder;
        mutable std::mutex lock;
        std::array<Scene, slots> scenes {}, pending {};
        std::array<juce::String, slots> previous;
        juce::String info { "Lettura in corso" };
        bool ready = false;
    };
}
