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
std::vector<uint8_t> B;
void shot (Ui& u, const std::string& n) { Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data());
  std::ofstream o ("/tmp/sh_" + n + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n"; for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); } }
Ui* mk (const char* pg) { Ui* u = new Ui; u->setFloppy ("L701_1.OUT", B); u->memVol = u->floppy.volumes[0]; u->memLoaded = true; u->smpTarget = 0; u->setPage (pg); return u; }
int main()
{
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary); B.assign (std::istreambuf_iterator<char> (f), {});
    { Ui* u = mk ("RateConvert"); u->mouseMove (100, 8 * 8 + 4); shot (*u, "1_RateConvert"); }
    { Ui* u = mk ("CompExpand"); u->mouseMove (300, 160); shot (*u, "2_CompExpand_box"); }
    { Ui* u = mk ("BitConvert"); u->mouseMove (100, 7 * 8 + 4); shot (*u, "3_BitConvert_From"); u->mouseDown (560, 180, -1); u->mouseUp(); u->mouseMove (16*23, 13*8+4); shot (*u, "4_BitConvert_WGraph"); }
    { Ui* u = mk ("Truncate"); u->mouseMove (100, 8 * 8 + 4); shot (*u, "5_Truncate_FromFade"); u->mouseDown (560, 180, -1); u->mouseUp(); u->mouseMove (16*10, 4*8+4); shot (*u, "6_Truncate_WGraph_Name"); }
    { Ui* u = mk ("CutSplice"); u->mouseDown (560, 180, -1); u->mouseUp(); u->mouseMove (16*34, 13*8+4); shot (*u, "7_CutSplice_WGraph_D"); u->mouseDown (16*40/2, 80, -1); u->mouseUp(); u->mouseMove (16*34, 13*8+4); shot (*u, "7b_CutSplice_WGraph_D_Punkt"); }
    { Ui* u = mk ("TimeStretch"); u->mouseDown (200, 140, -1); u->mouseUp(); u->mouseMove (16*36, 18*8+4); shot (*u, "8_TimeStretch_X"); }
}
