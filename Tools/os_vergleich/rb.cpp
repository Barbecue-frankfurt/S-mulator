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
  std::ofstream o ("/tmp/rb_" + n + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n"; for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); } }
int main()
{
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary); B.assign (std::istreambuf_iterator<char> (f), {});
    for (const char* pg : { "TimeStretch", "Truncate", "CutSplice", "AreaErase", "BitConvert" })
    { Ui u; u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.smpTarget = 0; u.setPage (pg);
      u.mouseDown (560, 180, -1); u.mouseUp(); u.mouseDown (320, 80, -1); u.mouseUp(); u.mouseMove (602, 150); shot (u, std::string (pg) + "_r"); u.mouseMove (37, 150); shot (u, std::string (pg) + "_l"); }
}
