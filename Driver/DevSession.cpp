// Controller di laboratorio per un solo pacchetto prodotto dalla stessa build.
// Tutte le decisioni di installazione e caricamento rimangono a Windows.
#include "../Source/DriverInventory.h"
#include "Temporary.h"
#include "PackageHashes.h"
#include <swdevice.h>
#include <cfgmgr32.h>
#include <devpkey.h>
#include <bcrypt.h>
#include <array>

namespace
{
    using namespace parallax_driver;
    constexpr auto caption = L"Parallax Mic | Prova temporanea senza firma";

    struct Handle
    {
        HANDLE value = nullptr;
        Handle() = default;
        Handle(const Handle&) = delete;
        Handle& operator=(const Handle&) = delete;
        ~Handle() { if (value && value != INVALID_HANDLE_VALUE) CloseHandle(value); }
    };

    Text executable()
    {
        wchar_t path[32768] {};
        DWORD length = GetModuleFileNameW(nullptr, path, 32768);
        if (!length || length >= 32768) throw DWORD(ERROR_BAD_PATHNAME);
        return path;
    }

    struct Package
    {
        Text folder = executable();
        std::array<Handle, 3> held;

        Package()
        {
            folder.resize(folder.find_last_of(L'\\') + 1);
            const wchar_t* names[] = { L"ParallaxMic.inf", L"ParallaxMic.sys", L"ParallaxMic.cat" };
            for (size_t i = 0; i < held.size(); ++i)
            {
                const auto file = folder + names[i];
                auto& handle = held[i].value;
                handle = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                     OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
                if (handle == INVALID_HANDLE_VALUE) throw GetLastError();
                BY_HANDLE_FILE_INFORMATION info {};
                if (!GetFileInformationByHandle(handle, &info) ||
                    (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
                    info.nFileSizeHigh || !info.nFileSizeLow || info.nFileSizeLow > 16 * 1024 * 1024)
                    throw DWORD(ERROR_INVALID_DATA);
                std::vector<BYTE> bytes(info.nFileSizeLow);
                DWORD read = 0;
                if (!ReadFile(handle, bytes.data(), info.nFileSizeLow, &read, nullptr)
                    || read != info.nFileSizeLow) throw DWORD(ERROR_READ_FAULT);

                BYTE digest[32] {};
                if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, bytes.data(), read,
                               digest, sizeof(digest)) < 0) throw DWORD(ERROR_INVALID_DATA);
                constexpr char digits[] = "0123456789ABCDEF";
                std::string hex;
                for (auto byte : digest)
                {
                    hex += digits[byte >> 4];
                    hex += digits[byte & 15];
                }
                if (hex != expectedHashes[i]) throw DWORD(ERROR_CRC);
            }
            if (!matchesInf(folder + names[0], true)) throw DWORD(ERROR_INVALID_DATA);
        }
    };

    struct Session
    {
        Package package;
        Handle lock, notified;
        HSWDEVICE device = nullptr;
        HRESULT enumeration = E_PENDING;
        wchar_t instance[MAX_DEVICE_ID_LEN] {}, inf[MAX_PATH] {};
        PCWSTR published = nullptr;
        ULONG problem = 0;

        ~Session() { disconnect(); }
        void check()
        {
            lock.value = CreateMutexW(nullptr, FALSE, L"Global\\ParallaxMicDev-Session");
            if (!lock.value) throw GetLastError();
            if (GetLastError() == ERROR_ALREADY_EXISTS || !scan().empty())
                throw DWORD(ERROR_ALREADY_EXISTS);
            notified.value = CreateEventW(nullptr, TRUE, FALSE, nullptr);
            if (!notified.value) throw GetLastError();
        }

        void stage()
        {
            PWSTR name = nullptr;
            const auto path = package.folder + L"ParallaxMic.inf";
            if (!SetupCopyOEMInfW(path.c_str(), nullptr, SPOST_PATH, SP_COPY_NOOVERWRITE,
                                  inf, MAX_PATH, nullptr, &name)) throw GetLastError();
            published = name;
        }

        static void CALLBACK enumerated(HSWDEVICE, HRESULT status, PVOID context, PCWSTR id)
        {
            auto& self = *static_cast<Session*>(context);
            if (SUCCEEDED(status))
            {
                if (!id || wcslen(id) >= MAX_DEVICE_ID_LEN) status = E_INVALIDARG;
                else wcscpy_s(self.instance, MAX_DEVICE_ID_LEN, id);
            }
            self.enumeration = status;
            SetEvent(self.notified.value);
        }

        void connect()
        {
            if (!published || !publishedName(published) || !matchesInf(inf, true))
                throw DWORD(ERROR_INVALID_DATA);
            // MULTI_SZ con due terminatori. Il dispositivo dura quanto il suo handle.
            const wchar_t ids[] = L"Parallax\\StereoMicDev\0";
            SW_DEVICE_CREATE_INFO info {};
            info.cbSize = sizeof(info);
            info.pszInstanceId = L"StereoMic";
            info.pszzHardwareIds = ids;
            info.pszDeviceDescription = L"Parallax Stereo Mic";
            info.CapabilityFlags = SWDeviceCapabilitiesRemovable | SWDeviceCapabilitiesDriverRequired;
            HRESULT hr = SwDeviceCreate(L"ParallaxMicDev", L"HTREE\\ROOT\\0", &info, 0, nullptr,
                                        enumerated, this, &device);
            if (FAILED(hr)) throw DWORD(hr);
            if (WaitForSingleObject(notified.value, 30000) != WAIT_OBJECT_0) throw DWORD(ERROR_TIMEOUT);
            if (FAILED(enumeration)) throw DWORD(enumeration);

            // Il completamento della callback conferma solo l'enumerazione.
            // Verificare anche avvio del nodo e associazione all'INF di questa prova.
            const auto deadline = GetTickCount64() + 30000;
            do
            {
                DEVINST node {};
                ULONG status = 0;
                if (CM_Locate_DevNodeW(&node, instance, CM_LOCATE_DEVNODE_NORMAL) == CR_SUCCESS
                    && CM_Get_DevNode_Status(&status, &problem, node, 0) == CR_SUCCESS)
                {
                    if (problem == CM_PROB_UNSIGNED_DRIVER) throw DWORD(ERROR_INVALID_IMAGE_HASH);
                    if ((status & DN_STARTED) && !(status & DN_HAS_PROBLEM))
                    {
                        Devices set;
                        SP_DEVINFO_DATA data {};
                        data.cbSize = sizeof(data);
                        wchar_t filename[MAX_PATH] {};
                        DEVPROPTYPE type = 0;
                        if (!SetupDiOpenDeviceInfoW(set.handle, instance, nullptr, 0, &data)
                            || !set.matches(data, true)
                            || !SetupDiGetDevicePropertyW(set.handle, &data, &DEVPKEY_Device_DriverInfPath,
                                &type, reinterpret_cast<BYTE*>(filename), sizeof(filename) - sizeof(wchar_t),
                                nullptr, 0)
                            || type != DEVPROP_TYPE_STRING || !equal(filename, published))
                            throw DWORD(ERROR_INVALID_DATA);
                        return;
                    }
                }
                Sleep(200);
            } while (GetTickCount64() < deadline);
            throw DWORD(ERROR_TIMEOUT);
        }

        void hold()
        {
            if (!MessageBoxW(nullptr,
                    L"Windows ha avviato il dispositivo temporaneo.\n\n"
                    L"Lascia aperta questa finestra. Apri Parallax Mic, premi Aggiorna e scegli il microfono. "
                    L"In Discord seleziona Parallax Stereo Mic.\n\n"
                    L"Per terminare, ferma il microfono, chiudi le app che usano il dispositivo e premi OK.",
                    caption, MB_OK | MB_ICONINFORMATION)) throw GetLastError();
        }

        void disconnect() noexcept
        {
            if (device)
            {
                // Dopo il ritorno non ci saranno altre callback su questo oggetto.
                SwDeviceClose(device);
                device = nullptr;
            }
        }

        void cleanup()
        {
            if (!published || !publishedName(published)) throw DWORD(ERROR_INVALID_DATA);
            // SwDeviceClose richiede la disconnessione in modo asincrono.
            if (*instance)
            {
                const auto deadline = GetTickCount64() + 10000;
                DEVINST node {};
                while (CM_Locate_DevNodeW(&node, instance, CM_LOCATE_DEVNODE_NORMAL) == CR_SUCCESS)
                {
                    if (GetTickCount64() >= deadline) throw DWORD(ERROR_BUSY);
                    Sleep(100);
                }
            }

            const auto owned = scan();
            if (owned.packages.size() != 1 || !equal(owned.packages.front(), published)
                || owned.nodes.size() > 1
                || (!owned.nodes.empty() && (!*instance || !equal(owned.nodes.front(), instance))))
                throw DWORD(ERROR_RETRY);
            bool reboot = false;
            removeSelected(owned, reboot, true);
            if (reboot) throw DWORD(ERROR_SUCCESS_REBOOT_REQUIRED);
        }
    };

    void report(const Result& result, ULONG problem)
    {
        Text message;
        if (result.step == Step::closed)
            message = L"Sessione terminata.";
        else if (result.step == Step::check)
            message = result.failure == ERROR_ALREADY_EXISTS
                ? L"Sessione o pacchetto Parallax gia' presente. Nessun aggiornamento eseguito."
                : L"Verifica del pacchetto o del sistema non riuscita.";
        else if (result.step == Step::stage)
            message = L"Windows non ha accettato il pacchetto. Nessun dispositivo creato.";
        else
            message = L"Il dispositivo non e' pronto. Windows puo' rifiutare i driver senza firma.";

        if (result.failure) message += L"\nErrore Windows " + std::to_wstring(result.failure);
        if (problem) message += L"\nProblema PnP " + std::to_wstring(problem);
        if (result.cleanup)
            message += L"\nRimozione incompleta (" + std::to_wstring(result.cleanup)
                    + L"). Chiudi le app audio e verifica i residui con ParallaxRemoveMic.exe. "
                      L"Se Windows chiede il riavvio, completalo prima di riprovare.";
        else if (result.step == Step::closed || result.step == Step::connect || result.step == Step::ready)
            message += L"\nPacchetto temporaneo rimosso.";
        MessageBoxW(nullptr, message.c_str(), caption,
                    MB_OK | (result.step == Step::closed && !result.cleanup ? MB_ICONINFORMATION : MB_ICONWARNING));
    }
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR command, int)
{
    using namespace parallax_driver;
    const std::string_view args(command);
    const bool probe = args == "--verify";
    if (!args.empty() && !probe && args != "--session") return 2;
    try
    {
        if (probe) { Package verify; return 0; }
        if (args.empty())
        {
            // Validazione locale anche prima di richiedere l'elevazione.
            Package verify;
            const auto path = executable();
            if (reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"runas", path.c_str(), L"--session",
                                                       nullptr, SW_SHOWNORMAL)) <= 32)
            {
                const auto error = GetLastError();
                if (error != ERROR_CANCELLED) throw error;
            }
            return 0;
        }
        Session session;
        if (MessageBoxW(nullptr, L"Richiedere a Windows il caricamento temporaneo di Parallax Stereo Mic? "
                         L"Il driver non ha firme digitali. Usa solo un ambiente di sviluppo autorizzato.\n\n"
                         L"Il pacchetto viene aggiunto al Driver Store. Alla chiusura verra' richiesta la rimozione. "
                         L"Nessuna modifica alle protezioni o all'avvio.",
                         caption, MB_YESNO | MB_DEFBUTTON2 | MB_ICONWARNING) != IDYES) return 0;
        const auto result = runTemporary(session);
        report(result, session.problem);
        return result.step == Step::closed && !result.cleanup ? 0 : 1;
    }
    catch (DWORD error)
    {
        if (!probe) report({ Step::check, error, 0 }, 0);
        return 1;
    }
}
