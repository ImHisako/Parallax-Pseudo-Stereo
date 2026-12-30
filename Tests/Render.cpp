// Render offline del nucleo DSP per le misure locali. Ingresso mono e uscita
// stereo interlacciata, entrambi float32 little-endian a 48 kHz.
#include "DSP/PseudoStereo.h"
#include <fstream>
#include <string_view>

int main(int argc, char** argv)
{
    if (argc != 3 && argc != 4)
        return 2;
    parallax::Controls controls;
    if (argc == 4)
    {
        const std::string_view mode = argv[3];
        if (mode != "3d" && mode != "4d" && mode != "8d" && mode != "ambisonics")
            return 2;
        controls.spatial = 1;
        controls.orbit = mode == "4d" || mode == "8d";
        controls.vertical = mode == "8d";
        controls.ambisonic = mode == "ambisonics";
    }
    std::ifstream input(argv[1], std::ios::binary);
    std::ofstream output(argv[2], std::ios::binary);
    if (! input || ! output)
        return 1;
    parallax::PseudoStereo stereo;
    stereo.prepare(48000);
    float mono;
    while (input.read(reinterpret_cast<char*>(&mono), sizeof mono))
    {
        const auto pair = stereo.process({ mono, mono }, controls, false);
        const float samples[] { pair.left, pair.right };
        output.write(reinterpret_cast<const char*>(samples), sizeof samples);
    }
    output.flush();
    return input.eof() && input.gcount() == 0 && output.good() ? 0 : 1;
}
