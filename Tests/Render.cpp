// Render offline del nucleo DSP per le misure locali. Ingresso mono e uscita
// stereo interlacciata, entrambi float32 little-endian a 48 kHz.
#include "DSP/PseudoStereo.h"
#include <fstream>

int main(int argc, char** argv)
{
    if (argc != 3)
        return 2;
    std::ifstream input(argv[1], std::ios::binary);
    std::ofstream output(argv[2], std::ios::binary);
    if (! input || ! output)
        return 1;
    parallax::PseudoStereo stereo;
    stereo.prepare(48000);
    float mono;
    while (input.read(reinterpret_cast<char*>(&mono), sizeof mono))
    {
        const auto pair = stereo.process({ mono, mono }, { 1, 0, 0 }, 120, 1, 1, 1, false);
        const float samples[] { pair.left, pair.right };
        output.write(reinterpret_cast<const char*>(samples), sizeof samples);
    }
    output.flush();
    return input.eof() && input.gcount() == 0 && output.good() ? 0 : 1;
}
