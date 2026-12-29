#include "Source/MicRouting.h"
#include <iostream>
#include <stdexcept>

namespace
{
    using parallax::MicDriver;
    using parallax::MicRouting;
    using Port = MicRouting::Port;
    constexpr auto vb = MicDriver::vbCable;
    constexpr auto custom = MicDriver::parallax;
    const Port send { L"Altoparlanti (Parallax Stereo Mic)", L"Parallax Stereo Mic", 2 };
    const Port microphone { L"Microfono (Parallax Stereo Mic)", L"Parallax Stereo Mic", 2 };
    const Port cableIn { L"CABLE Input (VB-Audio Virtual Cable)", L"VB-Audio Virtual Cable", 2 };
    const Port cableOut { L"CABLE Output (VB-Audio Virtual Cable)", L"VB-Audio Virtual Cable", 2 };
    const Port multi { L"CABLE In 16 Ch (VB-Audio Virtual Cable)", cableIn.adapter, 16 };
    const Port speakers { L"Speaker Out (AAF DCH Audio)", L"AAF DCH Audio", 2 };
    const Port source { L"Microphone (Razer Seiren V2 Pro)", L"Razer Seiren V2 Pro", 1 };

    void require(bool ok, const char* message)
    {
        if (! ok) throw std::runtime_error(message);
    }

    void selection()
    {
        MicRouting devices { { speakers }, { source } };
        require(devices.allowedInput(source.name), "Razer escluso");
        require(devices.destination(custom).empty() && devices.destination(vb).empty(), "Uscita fisica");
        devices.playback.push_back(send);
        devices.capture.push_back(microphone);
        require(devices.destination(custom) == send.name && devices.destination(vb).empty(), "Parallax localizzato");
        devices.playback.push_back(multi);
        devices.capture.push_back(cableOut);
        require(devices.destination(vb).empty(), "Selezionata la porta a 16 canali");
        devices.playback.push_back(cableIn);
        require(devices.destination(vb) == cableIn.name && devices.destination(custom) == send.name,
                "Coesistenza dei driver");
        require(! devices.allowedInput(microphone.name) && ! devices.allowedInput(cableOut.name),
                "Ritorno usato come microfono");
        devices.capture.push_back({ L"Voce", cableOut.adapter, 2 });
        require(! devices.allowedInput(L"Voce"), "Ritorno rinominato");
        devices.playback.push_back({ L"Parallax Send", L"Parallax Send", 2 });
        require(devices.destination(custom).empty() && devices.destination(vb) == cableIn.name, "Parallax ambiguo");
        devices.playback.push_back(cableIn);
        require(devices.destination(vb).empty(), "VB-CABLE ambiguo");
    }

    void cable()
    {
        MicRouting devices { { cableIn, multi }, { source, cableOut } };
        require(devices.destination(vb) == cableIn.name && devices.destination(custom).empty(), "VB-CABLE da solo");
        devices.playback[0].name = L"CABLE Input";
        devices.capture[1].name = L"CABLE Output";
        require(devices.destination(vb) == L"CABLE Input", "Nomi brevi");
        devices.capture[1].channels = 1;
        require(devices.destination(vb).empty(), "Registrazione mono");
        devices.capture.pop_back();
        require(devices.destination(vb).empty(), "CABLE Output assente");
        devices.capture.push_back(cableOut);
        devices.playback[0].adapter = speakers.adapter;
        require(devices.destination(vb).empty(), "Altoparlanti rinominati");
        devices.playback[0] = { L"CABLE Input (2- VB-Audio Virtual Cable)", L"2- VB-Audio Virtual Cable", 2 };
        require(devices.destination(vb).empty(), "Porte di due istanze diverse");
        devices.capture[1] = { L"CABLE Output (2- VB-Audio Virtual Cable)", L"2- VB-Audio Virtual Cable", 2 };
        require(devices.destination(vb) == devices.playback[0].name, "Istanza numerata");
        devices.capture.push_back({ devices.capture[1].name, source.adapter, 2 });
        require(devices.destination(vb).empty(), "Ingresso omonimo");
        devices.capture.push_back(source);
        require(! devices.allowedInput(source.name), "Microfono ambiguo");
    }
}

int main()
{
    try
    {
        selection();
        cable();
        std::cout << "MIC_ROUTING_OK parallax=ok vb_cable=ok feedback=blocked\n";
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
