// Utilità di build. Nessun programma di supporto viene distribuito con la DLL.
#include "Voicemeeter.h"
#include <filesystem>
#include <fstream>

int main()
{
    namespace vm = parallax::voicemeeter;
    juce::ScopedJuceInitialiser_GUI gui;
    ParallaxProcessor instance;
    instance.bank.apply(vm::voice(instance.bank), false);
    std::error_code error;
    std::filesystem::create_directories("XT", error);
    if (error) return 1;
    for (auto bus : { vm::Bus::b1, vm::Bus::b2 })
    {
        const auto name = bus == vm::Bus::b1 ? "Parallax-B1.txt" : "Parallax-B2.txt";
        std::ofstream classic(name, std::ios::binary);
        std::ofstream xt(std::filesystem::path("XT") / name, std::ios::binary);
        classic << vm::filter(bus, instance).toStdString();
        xt << vm::filter(bus, instance, vm::xtDefaultLibrary).toStdString();
        classic.close();
        xt.close();
        if (! classic || ! xt) return 1;
    }
    return 0;
}
