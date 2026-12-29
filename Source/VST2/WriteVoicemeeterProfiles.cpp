// Utilità di build. Nessun programma di supporto viene distribuito con la DLL.
#include "Voicemeeter.h"
#include <fstream>

int main()
{
    namespace vm = parallax::voicemeeter;
    juce::ScopedJuceInitialiser_GUI gui;
    ParallaxProcessor instance;
    instance.bank.apply(vm::voice(instance.bank), false);
    for (auto bus : { vm::Bus::b1, vm::Bus::b2 })
    {
        std::ofstream out(bus == vm::Bus::b1 ? "Parallax-B1.txt" : "Parallax-B2.txt", std::ios::binary);
        out << vm::filter(bus, instance).toStdString();
        out.close();
        if (! out) return 1;
    }
    return 0;
}
