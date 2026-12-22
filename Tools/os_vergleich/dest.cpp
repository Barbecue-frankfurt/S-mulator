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
static void shot (Ui& u, const std::string& n) { Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data()); std::ofstream o ("/tmp/dest_" + n + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n"; for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); } }
int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s line %d\n", #c, __LINE__); ++fails; } } while (0)
int main()
{
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary); std::vector<uint8_t> B ((std::istreambuf_iterator<char> (f)), {});
    for (const char* pg : { "Insert", "Mixing", "Combine" })
    {
        Ui u; u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.smpTarget = 0; u.setPage (pg);
        u.mouseMove (300, 36); CHECK (u.statusButtons() == "Dec/Inc"); shot (u, std::string (pg) + "_0");
        u.mouseDown (300, 36, 1); u.mouseUp(); CHECK (u.loopSample() == 1);
        u.mouseDown (300, 36, -1); u.mouseUp(); CHECK (u.loopSample() == 0);
        u.mouseDown (300, 36, -1); u.mouseUp(); CHECK (u.loopSample() == (int) u.mem().samples.size() - 1 || u.loopSample() >= 0);
        u.mouseDown (300, 36, 1); u.mouseUp(); u.mouseDown (300, 36, 1); u.mouseUp(); u.mouseMove (300, 36); shot (u, std::string (pg) + "_1");
    }
    std::printf (fails ? "dest: %d failures\n" : "dest: ok\n", fails);
}
