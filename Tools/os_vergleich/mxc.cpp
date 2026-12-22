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
static void shot (Ui& u, const std::string& n) { Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data()); std::ofstream o ("/tmp/mxc_" + n + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n"; for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); } }
int main()
{
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary); std::vector<uint8_t> B ((std::istreambuf_iterator<char> (f)), {});
    Ui u; u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.smpTarget = 0; u.setPage ("Mixing");
    u.inS2 = 3; u.inFd1 = 5700; u.inFd2 = 2400; u.inFd3 = 5736; u.inFd4 = 6300;
    u.mouseDown (560, 180, -1); u.mouseUp(); u.mouseMove (300, 120); shot (u, "w0");                 // like capture 11:40:33 (no cursor)
    u.tsCur = 583; u.tsZoomOn = true; u.tsZoomY = 3; u.mouseMove (300, 150); shot (u, "w1");       // like capture 11:46:13 (cursor at the start, Y 3, Fast)
    u.mouseDown (600, 195, -1); u.mouseUp(); u.mouseMove (5, 5); shot (u, "p");                     // like capture 11:45:45
}
