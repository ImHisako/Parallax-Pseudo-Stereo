#pragma once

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

namespace parallax_driver
{
    using Text = std::wstring;
    constexpr auto title = L"Parallax Stereo Mic";
    constexpr auto hardwareId = L"ROOT\\ParallaxMic";

    constexpr auto devHardwareId = L"Parallax\\StereoMicDev";
    constexpr auto devService = L"ParallaxMicDev";

    // La sessione possiede solo il nodo SWD creato per Parallax. Il vecchio
    // adattatore ROOT resta supportato dal programma di disinstallazione.
    inline bool equal(const Text& a, const wchar_t* b) { return _wcsicmp(a.c_str(), b) == 0; }

    inline bool publishedName(const Text& name)
    {
        return name.size() > 7 && equal(name.substr(0, 3), L"oem")
            && equal(name.substr(name.size() - 4), L".inf")
            && name.find_first_not_of(L"0123456789", 3) == name.size() - 4;
    }

    inline bool ours(const Text& hardware, const Text& service)
    {
        return (equal(hardware, hardwareId) && (service.empty() || equal(service, L"ParallaxMic")))
            || (equal(hardware, devHardwareId) && (service.empty() || equal(service, devService)));
    }

    inline bool identityMatches(const Text& original, const Text& provider, const Text& deviceClass,
                          const Text& model, const Text& service)
    {
        return equal(original, L"ParallaxMic.inf") && equal(provider, L"Parallax Audio")
            && equal(deviceClass, L"MEDIA") && !service.empty() && ours(model, service);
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

    inline bool matchesInf(const Text& path, bool developmentOnly = false)
    {
        Inf inf { SetupOpenInfFileW(path.c_str(), nullptr, INF_STYLE_WIN4, nullptr) };
        if (inf.handle == INVALID_HANDLE_VALUE) return false;
        const auto service = inf.field(L"ParallaxMic_SA.NT.Services", L"AddService");
        if (service.empty() || (developmentOnly && !equal(service, devService))) return false;
        return identityMatches(inf.original(),
                                inf.field(L"Strings", L"ProviderName"), inf.field(L"Version", L"Class"),
                                inf.field(L"ParallaxMic.NTamd64.10.0...19041", nullptr, 2), service);
    }

    struct Devices
    {
        HDEVINFO handle = SetupDiGetClassDevsW(&GUID_DEVCLASS_MEDIA, nullptr, nullptr, 0);
        Devices() { if (handle == INVALID_HANDLE_VALUE) throw GetLastError(); }
        ~Devices() { SetupDiDestroyDeviceInfoList(handle); }

        bool matches(SP_DEVINFO_DATA& device, bool developmentOnly = false) const
        {
            wchar_t hardware[2048] {}, service[256] {};
            DWORD kind = 0;
            if (!SetupDiGetDeviceRegistryPropertyW(handle, &device, SPDRP_HARDWAREID, &kind,
                 reinterpret_cast<BYTE*>(hardware), sizeof(hardware) - 2 * sizeof(wchar_t), nullptr)
                || kind != REG_MULTI_SZ || !ours(hardware, L"")
                || hardware[wcslen(hardware) + 1] != 0) return false;

            if (!SetupDiGetDeviceRegistryPropertyW(handle, &device, SPDRP_SERVICE, &kind,
                 reinterpret_cast<BYTE*>(service), sizeof(service) - sizeof(wchar_t), nullptr))
            {
                if (GetLastError() != ERROR_INVALID_DATA) throw GetLastError();
            }
            else if (kind != REG_SZ) return false;
            if (!ours(hardware, service)) return false;
            const auto id = instance(device);
            if (equal(hardware, devHardwareId))
                return _wcsnicmp(id.c_str(), L"SWD\\ParallaxMicDev\\", wcslen(L"SWD\\ParallaxMicDev\\")) == 0;
            return !developmentOnly && _wcsnicmp(id.c_str(), L"ROOT\\", 5) == 0;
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

    inline Text infDirectory()
    {
        wchar_t windows[MAX_PATH] {};
        const auto count = GetWindowsDirectoryW(windows, MAX_PATH);
        if (!count || count >= MAX_PATH) throw DWORD(ERROR_BAD_PATHNAME);
        return Text(windows) + L"\\INF\\";
    }

    inline Inventory scan()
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

    inline void removeSelected(const Inventory& selected, bool& reboot, bool developmentOnly = false)
    {
        if (selected.empty() || !(scan() == selected)) throw DWORD(ERROR_RETRY);
        for (const auto& id : selected.nodes)
        {
            Devices devices;
            SP_DEVINFO_DATA device {};
            device.cbSize = sizeof(device);
            if (!SetupDiOpenDeviceInfoW(devices.handle, id.c_str(), nullptr, 0, &device)
                || !devices.matches(device, developmentOnly)) throw DWORD(ERROR_RETRY);
            BOOL restart = FALSE;
            if (!DiUninstallDevice(nullptr, devices.handle, &device, 0, &restart)) throw GetLastError();
            reboot |= restart != FALSE;
        }
        for (const auto& name : selected.packages)
        {
            if (!publishedName(name) || !matchesInf(infDirectory() + name, developmentOnly)) throw DWORD(ERROR_RETRY);
            // Senza SUOI_FORCEDELETE. Windows rifiuta i pacchetti ancora in uso.
            if (!SetupUninstallOEMInfW(name.c_str(), 0, nullptr)) throw GetLastError();
        }
        if (!reboot && !scan().empty()) throw DWORD(ERROR_RETRY);
    }
}
