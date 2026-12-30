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
        enum class State { local, reading, saving, synced, unavailable, invalidXml, conflict, writeFailed };
        struct Status
        {
            State state;
            juce::String detail {};
        };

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
            info = { State::saving };
            notify();
            return true;
        }

        Status status() const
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
            std::optional<Status> error;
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
                    error = Status { State::invalidXml, file.getFileName() };
                    continue;
                }

                // Conflitto se una modifica esterna ha preceduto la scrittura.
                // L'utente deve scegliere esplicitamente se salvare di nuovo.
                if (requests[i] && text != previous[i])
                    error = Status { State::conflict, juce::String(int(i + 1)) };
                else if (requests[i])
                {
                    const auto xml = Bank::encode(*requests[i]);
                    juce::TemporaryFile temp(file);
                    if (! temp.getFile().replaceWithText(xml) || ! temp.overwriteTargetFileWithTemporary())
                    {
                        error = Status { State::writeFailed };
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
            if (! available) info = { State::unavailable };
            else if (error) info = *error;
            else if (info.state == State::reading || info.state == State::saving
                     || info.state == State::unavailable || info.state == State::invalidXml)
                info = { State::synced, folder.getFileName() };
        }

        const juce::File folder;
        mutable std::mutex lock;
        std::array<Scene, slots> scenes {}, pending {};
        std::array<juce::String, slots> previous;
        Status info { State::reading };
        bool ready = false;
    };
}
