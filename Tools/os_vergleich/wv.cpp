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
static std::vector<uint8_t> B;
static void shot (Ui& u, const std::string& n) { Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data());
  std::ofstream o ("/tmp/wv_" + n + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n"; for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); } }
int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s line %d\n", #c, __LINE__); ++fails; } } while (0)
int main()
{
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary); B.assign (std::istreambuf_iterator<char> (f), {});
    for (const char* pg : { "TimeStretch", "Truncate", "CutSplice", "AreaErase", "BitConvert" })
    {
        Ui u; u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.smpTarget = 0; u.setPage (pg);
        // mark an area with the right button in the strip (drag), then a Current Point in the detail
        u.mouseMove (150, 138); u.mouseDown (150, 138, 1); u.mouseMove (260, 138); u.mouseUp();
        CHECK (u.tsHas && u.tsAb > u.tsAa);
        u.mouseDown (200, 175, -1); u.mouseUp(); CHECK (u.tsTime >= 0);
        const long t = u.tsTime;
        if (std::string (pg) == "TimeStretch") { u.mouseDown (60, 7 * 8 + 4, -1); u.mouseUp(); CHECK (u.wF() == t); } else { const long f0 = u.wF(); u.mouseDown (60, 7 * 8 + 4, 1); u.mouseUp(); CHECK (u.wF() != f0 || f0 == 0); }                   // From label: From = Current Point
        u.mouseMove (200, 175); shot (u, std::string (pg) + "_n");
        u.mouseDown (560, 180, -1); u.mouseUp(); CHECK (u.tsSearch);
        u.mouseMove (300, 80); shot (u, std::string (pg) + "_w");
        u.mouseDown (600, 195, -1); u.mouseUp(); CHECK (! u.tsSearch);                        // Param back
        // move box: left box moves the area
        const long a0 = u.tsAa; u.mouseDown (37, 175, -1); u.mouseUp(); CHECK (u.tsAa != a0 || a0 == 0);
        // play bar
        { const int yb = (u.wg().pb0 + u.wg().pb1) / 2; u.mouseDown (200, yb, -1); CHECK (u.plZone == 14); u.mouseUp(); }
    }
    std::printf (fails ? "wv: %d failures\n" : "wv: ok\n", fails);
}
