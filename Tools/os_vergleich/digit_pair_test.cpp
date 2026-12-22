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
std::vector<uint8_t> B; int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s line %d\n", #c, __LINE__); ++fails; } } while (0)
void shot (Ui& u, const std::string& n) { Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data());
  std::ofstream o ("/tmp/dg_" + n + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n"; for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); } }
Ui* mk (const char* pg) { Ui* u = new Ui; u->setFloppy ("L701_1.OUT", B); u->memVol = u->floppy.volumes[0]; u->memLoaded = true; u->smpTarget = 0; u->setPage (pg); return u; }
int main()
{
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary); B.assign (std::istreambuf_iterator<char> (f), {});
    { Ui* u = mk ("CutSplice"); u->csFade = 5700;
      for (int c : { 27, 25, 23 }) { u->mouseMove (c * 16 + 4, 7 * 8 + 4); shot (*u, "cs_" + std::to_string (c)); }
      u->mouseMove (22 * 16 + 4, 7 * 8 + 4); u->mouseDown (22 * 16 + 4, 7 * 8 + 4, 1); u->mouseUp(); CHECK (u->csFrom == 10000);
      u->mouseMove (24 * 16 + 4, 7 * 8 + 4); u->mouseDown (24 * 16 + 4, 7 * 8 + 4, 1); u->mouseUp(); CHECK (u->csFrom == 10100); }
    { Ui* u = mk ("TimeStretch"); u->mouseMove (13 * 16 + 4, 7 * 8 + 4); u->mouseDown (13 * 16 + 4, 7 * 8 + 4, 1); u->mouseUp(); CHECK (u->tsFrom == 10000); shot (*u, "ts"); }
    { Ui* u = mk ("Truncate"); u->mouseMove (23 * 16 + 4, 8 * 8 + 4); u->mouseDown (23 * 16 + 4, 8 * 8 + 4, 1); u->mouseUp(); CHECK (u->trFF == 10000); }
    { Ui* u = mk ("LoopSmooth"); const long s0 = u->mem().samples[0].startW; u->mouseMove (13 * 16 + 4, 7 * 8 + 4); shot (*u, "loop"); u->mouseDown (13 * 16 + 4, 7 * 8 + 4, 1); u->mouseUp(); std::printf ("loop start %ld -> %ld\n", s0, u->mem().samples[0].startW); }
    std::printf (fails ? "dg: %d failures\n" : "dg: ok\n", fails);
}
