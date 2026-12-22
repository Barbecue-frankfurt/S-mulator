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
int fails=0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s line %d\n", #c, __LINE__); ++fails; } } while (0)
void shot (Ui& u, const std::string& n) { Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data());
  std::ofstream o ("/tmp/pp_" + n + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n"; for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); } }
int main(int, char** argv){ std::ifstream f (argv[1], std::ios::binary); std::vector<uint8_t> B ((std::istreambuf_iterator<char> (f)), {});
 Ui u; u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.selectPerf (0); u.go ("PerfPlay1");
 const int y = 9 * 8 + 4;
 for (int c : { 3, 27, 32, 37, 10 }) { u.mouseMove (c * 16 + 4, y); shot (u, std::to_string (c)); }
 std::printf (fails ? "fail\n" : "pp: ok\n"); }
