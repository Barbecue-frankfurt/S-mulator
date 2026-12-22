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
static void shot (Ui& u, const std::string& n)
{ Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data());
  std::ofstream o ("/tmp/sf_" + n + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n"; for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); } }
int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s line %d\n", #c, __LINE__); ++fails; } } while (0)
static std::vector<uint8_t> B;
static void mk (Ui& u, const char* pg) { u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.smpTarget = 0;
  for (int p = 0; p < 16; ++p) u.part[p].patch = u.memVol.perfMaps.empty() ? -1 : u.memVol.perfMaps[0].patch[p]; u.setPage (pg); u.mx = u.my = -1; Screen s; u.render (s); }
static void click (Ui& u, int x, int y, int d) { u.mouseMove (x, y); u.mouseDown (x, y, d); u.mouseUp(); }
static int rowY (int r) { return r * 8 + 4; }
int main()
{
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary); B.assign (std::istreambuf_iterator<char> (f), {});
    { Ui u; mk (u, "PartialTVA"); u.mouseMove (6, 36); shot (u, "hover_partial");
      click (u, 6, 36, -1); CHECK (u.selPatch && u.patPart == -4); u.mx = 300; u.my = rowY (10); shot (u, "selpartial");
      click (u, 300, rowY (10), -1); CHECK (u.curPartial == 2 && ! u.selPatch); }
    { Ui u; mk (u, "PatchSplit"); click (u, 6, rowY (7), -1); CHECK (u.selPatch && u.patPart == -4 && u.ptFor == 1); u.mx = 300; u.my = rowY (9); shot (u, "selpartial_split");
      click (u, 300, rowY (9), -1); u.splitSync(); CHECK (u.splPart == 2); }
    { Ui u; mk (u, "PatchCommon"); click (u, 6, 36, -1); CHECK (u.selPatch && u.patPart == -3); u.mx = 300; u.my = rowY (9); shot (u, "selpatch_common");
      click (u, 300, rowY (9), -1); CHECK (u.curPatch == 1); }
    { Ui u; mk (u, "PartialSMT"); click (u, 6, rowY (9), -1); CHECK (u.selSample && u.smpFor == 1); shot (u, "selsample_smt");
      click (u, 300, rowY (10), -1); CHECK (! u.selSample && u.mem().partials[(size_t) u.curPartial].smp[1] >= 0); }
    { Ui u; mk (u, "Mixing"); click (u, 6, rowY (10), -1); CHECK (u.smpFor == 11); click (u, 300, rowY (12), -1); CHECK (u.inS2 >= 0 && ! u.selSample); }
    { Ui u; mk (u, "SysMIDI"); click (u, 15 * 16 + 6, rowY (16), -1); CHECK (u.smpFor == 20); click (u, 300, rowY (11), -1); CHECK (u.sys.srcSmp == u.selOrder()[3]); }
    { Ui u; mk (u, "PerfEQ"); click (u, 6, 36, 1); CHECK (u.ascii && u.patNameIdx == 10000); u.asciiBuf = "MLT:Neu Name"; u.asciiKey (13); CHECK (u.mem().perfNames[0].substr (0, 12) == "MLT:Neu Name"); }
    { Ui u; mk (u, "TimeStretch"); click (u, 6, 36, 1); CHECK (u.ascii && u.patNameIdx >= 30000); u.asciiBuf = "XYZ"; u.asciiKey (13); CHECK (u.mem().samples[(size_t) u.loopSample()].name.substr (0, 3) == "XYZ"); }
    { Ui u; mk (u, "PartialLFO"); click (u, 6, 36, 1); CHECK (u.ascii && u.patNameIdx == 20000); }
    { Ui u; mk (u, "PatchCommon"); u.mouseMove (40, 36); CHECK (u.statusButtons() == "Dec/Inc"); shot (u, "name_common"); }
    { Ui u; mk (u, "PartialCommon"); click (u, 6, 36, -1); u.mouseMove (40, 98); shot (u, "pc_select");
      const size_t n0 = u.mem().partials.size(); click (u, 150, 178, -1); CHECK (u.ascii && u.patNameIdx == 40000); u.asciiBuf = "NEW:Test"; u.asciiKey (13);
      CHECK (u.mem().partials.size() == n0 + 1 && u.curPartial == (int) n0 && ! u.selPatch); }
    std::printf (fails ? "symf: %d failures\n" : "symf: ok\n", fails);
}
