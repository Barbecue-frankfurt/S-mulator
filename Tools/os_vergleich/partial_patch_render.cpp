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
  std::ofstream o ("/tmp/pp6_" + n + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n"; for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); } }
Ui* mk () { Ui* u = new Ui; u->setFloppy ("L701_1.OUT", B); u->memVol = u->floppy.volumes[0]; u->memLoaded = true; return u; }
int main ()
{
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary); B.assign (std::istreambuf_iterator<char> (f), {});
    for (const char* pg : { "PartialTVA", "PartialTVF" }) { Ui* u = mk(); u->go ("PartialQS"); u->go (pg); u->mouseMove (560, 110); shot (*u, pg); }
    { Ui* u = mk(); u->floppy = decltype (u->floppy) (); u->setPage ("PartialTVA"); u->mx = u->my = -1; shot (*u, "TVA_nurSpeicher"); }
    { Ui* u = mk(); u->setPage ("PatchSplit"); u->mouseMove (12 * 16, 7 * 8 + 4); shot (*u, "PatchSplit"); }
    { Ui* u = mk(); u->setPage ("PatchControl"); u->mouseMove (9 * 16, 9 * 8 + 4); shot (*u, "PatchControl"); u->mouseMove (28 * 16 + 4, 20 * 8 + 4); shot (*u, "PatchControl_Tabelle"); }
}
