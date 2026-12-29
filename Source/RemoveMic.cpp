// Rimozione interattiva del solo adattatore Parallax. Nessun percorso, ID
// dispositivo o nome di pacchetto può essere fornito sulla riga di comando.
#include "DriverInventory.h"

namespace
{
    using namespace parallax_driver;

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
            && ours(devHardwareId, devService) && !ours(devHardwareId, L"ParallaxMic")
            && !ours(hardwareId, devService) && !match(L"ParallaxMic.inf", L"Parallax Audio", devHardwareId)
            && identityMatches(L"ParallaxMic.inf", L"Parallax Audio", L"MEDIA", devHardwareId, devService)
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
    using namespace parallax_driver;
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
