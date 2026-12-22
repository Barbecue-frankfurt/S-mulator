#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <fstream>
#include <iterator>
#include <cstdio>
#define private public
#include "Source/Screen760/S760Ui.h"
#undef private
using namespace s760;
int main (int argc, char** argv)
{
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary);
    std::vector<uint8_t> b ((std::istreambuf_iterator<char> (f)), {});
    for (int i = 2; i + 1 < argc; i += 2)
    {
        Ui u; if (std::atoi (argv[i + 1])) { u.setFloppy ("L701_1.OUT", b); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.smpTarget = 0; }
        u.setPage (argv[i]); u.mx = u.my = -1;
        Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data());
        std::ofstream o (std::string (argv[1]) + argv[i] + "_" + argv[i + 1] + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n";
        for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); }
    }
}
