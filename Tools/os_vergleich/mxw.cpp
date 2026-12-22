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
static std::vector<uint32_t> px (Ui& u) { Screen s; u.render (s); std::vector<uint32_t> r ((size_t) kW * kH); s.toRgb (r.data()); return r; }
static void shot (Ui& u, const std::string& n) { auto rgb = px (u); std::ofstream o ("/tmp/mxw_" + n + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n"; for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); } }
int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s line %d\n", #c, __LINE__); ++fails; } } while (0)
// wave rule check: inside the box rect [x0,x1) x [y0,y1) frame rows/cols, no wave colour (white/blue/red/cyan) on the yellow frame lines
static int overYellow (Ui& u, const std::vector<uint32_t>& before, int x0, int x1, const std::vector<int>& rows)
{ (void) u; int bad = 0; for (int y : rows) for (int x = x0; x < x1; ++x) { const uint32_t c = before[(size_t) y * kW + x] & 0xffffff; const int r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255; if (! (r > 180 && g > 180 && b < 120)) ++bad; } return bad; }
int main()
{
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary); std::vector<uint8_t> B ((std::istreambuf_iterator<char> (f)), {});
    auto mk = [&] (Ui& u, const char* pg) { u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.smpTarget = 0; u.setPage (pg); };
    { Ui u; mk (u, "Mixing"); CHECK (u.inSlot2() == u.inSlot1()); CHECK (u.inKey == 0);
      u.inS2 = 3; u.inFd1 = 5700; u.inFd2 = 2400; u.inFd3 = 5736; u.inFd4 = 6300; u.mouseMove (600, 92); shot (u, "param");
      auto p = px (u);
      int bad = 0; for (int d : { 0, 40 }) bad += overYellow (u, p, 32, 492, { 130 + d, 131 + d, 151 + d });     // thick line + bottom line of both strips stay yellow
      CHECK (bad == 0); if (bad) std::printf ("  %d pixels over the yellow lines\n", bad);
      u.mouseMove (300, 83); CHECK (u.statusButtons() == "Dec/Inc");
      u.mouseDown (560, 180, -1); u.mouseUp(); CHECK (u.tsSearch && u.loopSample() == u.inSlot1());
      u.mouseMove (300, 120); shot (u, "w_empty");
      u.mouseDown (150, 85, 1); u.mouseMove (250, 85); u.mouseUp(); CHECK (u.tsHas);
      u.mouseMove (300, 85); CHECK (u.statusButtons() == "Mark/Area"); shot (u, "w_area");
      u.mouseDown (60, 52, -1); u.mouseUp(); CHECK (u.tsCur >= 0 && ! u.tsHas);
      u.mouseDown (300, 150, -1); u.mouseUp(); CHECK (u.tsTime >= 0);
      u.mouseMove (300, 150); shot (u, "w_detail");
      auto q = px (u); int bad2 = overYellow (u, q, 32, 608, { 66, 67, 102 }); CHECK (bad2 == 0); if (bad2) std::printf ("  W.Graph: %d pixels over the yellow lines\n", bad2);
      u.mouseDown (33 * 16, 36, -1); u.mouseUp(); CHECK (u.inTarget == 1 && u.loopSample() == 3);
      u.mouseDown (600, 195, -1); u.mouseUp(); CHECK (! u.tsSearch); }
    for (const char* pg : { "Truncate", "CutSplice", "AreaErase", "BitConvert", "TimeStretch" })
    {
        Ui u; mk (u, pg); u.trFF = 3000; u.trTF = 2000; u.csFade = 2000; u.mouseMove (5, 5); auto p = px (u); const auto g = u.wg();
        const int thick = g.kind == 1 ? 130 : g.kind == 2 ? 126 : 124;
        int bad = overYellow (u, p, 32, 492, { thick, thick + 1, g.kind == 0 ? 152 : 153, g.ov0, g.kind == 0 ? 119 : g.kind == 1 ? 124 : 120 });
        CHECK (bad == 0); if (bad) std::printf ("  %s: %d pixels over the yellow lines\n", pg, bad);
        shot (u, std::string (pg));
        u.mouseMove (300, (g.pb0 + g.pb1) / 2); CHECK (u.statusButtons() == "Play/Hold");
        u.mouseMove (300, (g.st0 + g.st1) / 2); CHECK (u.statusButtons() == "Mark/Area");
        u.mouseMove (17, (g.lb0 + g.lb1) / 2); CHECK (u.statusButtons() == "Play/Hold");
    }
    std::printf (fails ? "mxw: %d failures\n" : "mxw: ok\n", fails);
}
