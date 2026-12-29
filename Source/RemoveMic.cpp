// Rimozione interattiva del solo adattatore Parallax. Nessun percorso, ID
// dispositivo o nome di pacchetto può essere fornito sulla riga di comando.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <setupapi.h>
#include <newdev.h>
#include <initguid.h>
#include <devguid.h>
#include <algorithm>
#include <cwchar>
#include <string>
#include <string_view>
#include <vector>

namespace
{
    using Text = std::wstring;
    constexpr auto title = L"Parallax Stereo Mic";
    constexpr auto hardwareId = L"ROOT\\ParallaxMic";

    bool equal(const Text& a, const wchar_t* b) { return _wcsicmp(a.c_str(), b) == 0; }

    bool publishedName(const Text& name)
    {
        return name.size() > 7 && equal(name.substr(0, 3), L"oem")
            && equal(name.substr(name.size() - 4), L".inf")
            && name.find_first_not_of(L"0123456789", 3) == name.size() - 4;
    }

    bool ours(const Text& hardware, const Text& service)
    {
        return equal(hardware, hardwareId) && (service.empty() || equal(service, L"ParallaxMic"));
    }

    bool identityMatches(const Text& original, const Text& provider, const Text& deviceClass,
                          const Text& model, const Text& service)
    {
        return equal(original, L"ParallaxMic.inf") && equal(provider, L"Parallax Audio")
            && equal(deviceClass, L"MEDIA") && equal(model, hardwareId) && equal(service, L"ParallaxMic");
    }

    struct Inf
    {
        HINF handle;
        ~Inf() { if (handle != INVALID_HANDLE_VALUE) SetupCloseInfFile(handle); }

        Text field(const wchar_t* section, const wchar_t* key, DWORD index = 1) const
        {
            INFCONTEXT ctx {};
            wchar_t value[512] {};
            if (SetupFindFirstLineW(handle, section, key, &ctx)
                && SetupGetStringFieldW(&ctx, index, value, 512, nullptr)) return value;
            return {};
        }

        Text original() const
        {
            DWORD bytes = 0;
            if (!SetupGetInfInformationW(handle, INFINFO_INF_SPEC_IS_HINF, nullptr, 0, &bytes) || !bytes)
                return {};
            std::vector<BYTE> storage(bytes);
            auto* info = reinterpret_cast<SP_INF_INFORMATION*>(storage.data());
            SP_ORIGINAL_FILE_INFO_W file {};
            file.cbSize = sizeof(file);
            if (SetupGetInfInformationW(handle, INFINFO_INF_SPEC_IS_HINF, info, bytes, nullptr)
                && SetupQueryInfOriginalFileInformationW(info, 0, nullptr, &file))
                return file.OriginalInfName;
            return {};
        }
    };

    bool matchesInf(const Text& path)
    {
        Inf inf { SetupOpenInfFileW(path.c_str(), nullptr, INF_STYLE_WIN4, nullptr) };
        if (inf.handle == INVALID_HANDLE_VALUE) return false;
        const auto service = inf.field(L"ParallaxMic_SA.NT.Services", L"AddService");
        if (!equal(service, L"ParallaxMic")) return false;
        return identityMatches(inf.original(),
                                inf.field(L"Strings", L"ProviderName"), inf.field(L"Version", L"Class"),
                                inf.field(L"ParallaxMic.NTamd64.10.0...19041", nullptr, 2), service);
    }

    struct Devices
    {
        HDEVINFO handle = SetupDiGetClassDevsW(&GUID_DEVCLASS_MEDIA, L"ROOT", nullptr, 0);
        Devices() { if (handle == INVALID_HANDLE_VALUE) throw GetLastError(); }
        ~Devices() { SetupDiDestroyDeviceInfoList(handle); }

        bool matches(SP_DEVINFO_DATA& device) const
        {
            wchar_t hardware[2048] {}, service[256] {};
            DWORD kind = 0;
            if (!SetupDiGetDeviceRegistryPropertyW(handle, &device, SPDRP_HARDWAREID, &kind,
                 reinterpret_cast<BYTE*>(hardware), sizeof(hardware) - 2 * sizeof(wchar_t), nullptr)
                || kind != REG_MULTI_SZ || !equal(hardware, hardwareId)
                || hardware[wcslen(hardware) + 1] != 0) return false;

            if (!SetupDiGetDeviceRegistryPropertyW(handle, &device, SPDRP_SERVICE, &kind,
                 reinterpret_cast<BYTE*>(service), sizeof(service) - sizeof(wchar_t), nullptr))
            {
                if (GetLastError() != ERROR_INVALID_DATA) throw GetLastError();
            }
            else if (kind != REG_SZ) return false;
            return ours(hardware, service);
        }

        Text instance(SP_DEVINFO_DATA& device) const
        {
            wchar_t id[512] {};
            if (!SetupDiGetDeviceInstanceIdW(handle, &device, id, 512, nullptr)) throw GetLastError();
            return id;
        }
    };

    struct Inventory
    {
        std::vector<Text> nodes, packages;
        bool empty() const { return nodes.empty() && packages.empty(); }
        bool operator==(const Inventory& other) const
        {
            return nodes == other.nodes && packages == other.packages;
        }

        Text describe() const
        {
            Text message = L"Disinstallare Parallax Stereo Mic da Windows?\n\n";
            for (const auto& id : nodes) message += L"Dispositivo    " + id + L"\n";
            for (const auto& name : packages) message += L"ParallaxMic.inf    " + name + L"\n";
            return message + L"\nChiudi prima le app audio. I plugin e i preset rimarranno sul PC.";
        }
    };

    Text infDirectory()
    {
        wchar_t windows[MAX_PATH] {};
        const auto count = GetWindowsDirectoryW(windows, MAX_PATH);
        if (!count || count >= MAX_PATH) throw DWORD(ERROR_BAD_PATHNAME);
        return Text(windows) + L"\\INF\\";
    }

    Inventory scan()
    {
        Inventory result;
        Devices devices;
        SP_DEVINFO_DATA device {};
        device.cbSize = sizeof(device);
        for (DWORD i = 0; ; ++i)
        {
            if (!SetupDiEnumDeviceInfo(devices.handle, i, &device))
            {
                if (GetLastError() == ERROR_NO_MORE_ITEMS) break;
                throw GetLastError();
            }
            if (devices.matches(device)) result.nodes.push_back(devices.instance(device));
        }

        DWORD count = 0;
        if (!SetupGetInfFileListW(nullptr, INF_STYLE_WIN4, nullptr, 0, &count) || !count)
            throw GetLastError();
        std::vector<wchar_t> files(count + 2);
        if (!SetupGetInfFileListW(nullptr, INF_STYLE_WIN4, files.data(), count, nullptr))
            throw GetLastError();
        const auto folder = infDirectory();
        for (auto* name = files.data(); *name; name += wcslen(name) + 1)
            if (publishedName(name) && matchesInf(folder + name)) result.packages.emplace_back(name);
        std::sort(result.nodes.begin(), result.nodes.end());
        std::sort(result.packages.begin(), result.packages.end());
        return result;
    }

    void removeSelected(const Inventory& selected, bool& reboot)
    {
        if (selected.empty() || !(scan() == selected)) throw DWORD(ERROR_RETRY);
        for (const auto& id : selected.nodes)
        {
            Devices devices;
            SP_DEVINFO_DATA device {};
            device.cbSize = sizeof(device);
            if (!SetupDiOpenDeviceInfoW(devices.handle, id.c_str(), nullptr, 0, &device)
                || !devices.matches(device)) throw DWORD(ERROR_RETRY);
            BOOL restart = FALSE;
            if (!DiUninstallDevice(nullptr, devices.handle, &device, 0, &restart)) throw GetLastError();
            reboot |= restart != FALSE;
        }
        for (const auto& name : selected.packages)
        {
            if (!publishedName(name) || !matchesInf(infDirectory() + name)) throw DWORD(ERROR_RETRY);
            // Senza SUOI_FORCEDELETE. Windows rifiuta i pacchetti ancora in uso.
            if (!SetupUninstallOEMInfW(name.c_str(), 0, nullptr)) throw GetLastError();
        }
        if (!reboot && !scan().empty()) throw DWORD(ERROR_RETRY);
    }

    bool selfTest()
    {
        const auto match = [](const Text& original, const Text& provider, const Text& model)
        {
            return identityMatches(original, provider, L"MEDIA", model, L"ParallaxMic");
        };
        return publishedName(L"oem42.inf") && publishedName(L"OEM1.INF")
            && !publishedName(L"oem.inf") && !publishedName(L"oem4x.inf")
            && !publishedName(L"..\\oem2.inf") && !publishedName(L"oem1.inf.bak")
            && ours(L"ROOT\\PARALLAXMIC", L"ParallaxMic") && ours(hardwareId, L"")
            && !ours(L"USB\\Razer", L"ParallaxMic") && !ours(L"ROOT\\ParallaxMic2", L"ParallaxMic")
            && !ours(hardwareId, L"Other") && match(L"ParallaxMic.inf", L"Parallax Audio", hardwareId)
            && !match(L"other.inf", L"Parallax Audio", hardwareId)
            && !match(L"ParallaxMic.inf", L"Other", hardwareId)
            && !match(L"ParallaxMic.inf", L"Parallax Audio", L"ROOT\\Other")
            && !(Inventory { { L"ROOT\\MEDIA\\0000" }, { L"oem1.inf" } }
                 == Inventory { { L"ROOT\\MEDIA\\0000" }, { L"oem2.inf" } });
    }
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR command, int)
{
    const std::string_view args(command);
    if (args == "--self-test") return selfTest() ? 0 : 1;
    if (args == "--verify-inf") return matchesInf(L".\\ParallaxMic.inf") ? 0 : 1;
    const bool probe = args == "--scan-only";
    if (!args.empty() && !probe && args != "--confirm") return 2;
    bool reboot = false;
    try
    {
        const auto selected = scan();
        if (probe) return 0;
        if (selected.empty())
        {
            MessageBoxW(nullptr, L"Nessun dispositivo o pacchetto Parallax Stereo Mic riconosciuto.",
                        title, MB_OK | MB_ICONINFORMATION);
            return 0;
        }
        if (args.empty())
        {
            wchar_t path[32768] {};
            const auto length = GetModuleFileNameW(nullptr, path, 32768);
            if (!length || length >= 32768) throw DWORD(ERROR_BAD_PATHNAME);
            if (reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"runas", path, L"--confirm",
                                                       nullptr, SW_SHOWNORMAL)) <= 32)
            {
                const auto error = GetLastError();
                if (error != ERROR_CANCELLED) throw error;
            }
            return 0;
        }
        if (MessageBoxW(nullptr, selected.describe().c_str(), title,
                        MB_YESNO | MB_DEFBUTTON2 | MB_ICONQUESTION) != IDYES) return 0;
        removeSelected(selected, reboot);
        MessageBoxW(nullptr, reboot ? L"Rimozione avviata. Riavvia Windows per completarla."
                                  : L"Parallax Stereo Mic disinstallato.",
                    title, MB_OK | MB_ICONINFORMATION);
        return 0;
    }
    catch (DWORD error)
    {
        if (!probe)
        {
            Text message = L"Rimozione non completata. Errore Windows " + std::to_wstring(error);
            message += reboot ? L". Riavvia Windows e riprova." : L". Chiudi le app audio e riprova.";
            MessageBoxW(nullptr, message.c_str(), title, MB_OK | MB_ICONWARNING);
        }
        return 1;
    }
}
