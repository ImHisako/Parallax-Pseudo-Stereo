#pragma once

#include <string>
#include <vector>

namespace parallax
{
    enum class MicDriver { parallax = 1, vbCable = 2 };

    // Inventario dei soli endpoint attivi. Consultato sul thread dell'interfaccia.
    // WASAPI apre per nome, quindi anche un omonimo su un'altra scheda è ambiguo.
    struct MicRouting
    {
        struct Port
        {
            std::wstring name, adapter;
            unsigned channels = 0;
        };
        std::vector<Port> playback, capture;

        static bool isParallax(const std::wstring& adapter)
        {
            return adapter == L"Parallax Stereo Mic" || adapter == L"Parallax Send";
        }

        static bool isCable(const std::wstring& adapter)
        {
            // Windows può anteporre un numero all'istanza del dispositivo.
            constexpr auto cable = L"VB-Audio Virtual Cable";
            if (adapter == cable) return true;
            const auto digits = adapter.find_first_not_of(L"0123456789");
            return digits > 0 && digits != std::wstring::npos
                && adapter.compare(digits, 2, L"- ") == 0 && adapter.substr(digits + 2) == cable;
        }

        static bool cablePort(const Port& port, const std::wstring& label)
        {
            return isCable(port.adapter) && (port.name == label
                || port.name == label + L" (" + port.adapter + L")");
        }

        static const Port* unique(const std::vector<Port>& ports, const std::wstring& name)
        {
            const Port* found = nullptr;
            for (const auto& port : ports)
                if (port.name == name)
                {
                    if (found) return nullptr;
                    found = &port;
                }
            return found;
        }

        bool allowedInput(const std::wstring& name) const
        {
            const auto* port = unique(capture, name);
            return port && ! name.empty() && ! port->adapter.empty()
                && ! isParallax(port->adapter) && ! isCable(port->adapter);
        }

        std::wstring destination(MicDriver driver) const
        {
            const Port* target = nullptr;
            for (const auto& port : playback)
            {
                if (driver == MicDriver::parallax)
                {
                    if (! isParallax(port.adapter)) continue;
                }
                else if (driver != MicDriver::vbCable || ! cablePort(port, L"CABLE Input")) continue;
                if (target || port.name.empty() || ! unique(playback, port.name)) return {};
                target = &port;
            }
            if (! target || target->channels == 1) return {};
            if (driver == MicDriver::vbCable)
            {
                // L'ingresso di Discord deve essere disponibile sullo stesso cavo.
                // "CABLE In 16 Ch" è una porta separata, non la destinazione stereo.
                const Port* receiver = nullptr;
                for (const auto& port : capture)
                    if (cablePort(port, L"CABLE Output") && port.adapter == target->adapter)
                    {
                        if (receiver || ! unique(capture, port.name)) return {};
                        receiver = &port;
                    }
                if (! receiver || receiver->channels < 2) return {};
            }
            return target->name;
        }
    };
}
