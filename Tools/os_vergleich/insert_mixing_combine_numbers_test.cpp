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
  std::ofstream o ("/tmp/imc_" + n + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n"; for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); } }
Ui* mk (const char* pg) { Ui* u = new Ui; u->setFloppy ("L701_1.OUT", B); u->memVol = u->floppy.volumes[0]; u->memLoaded = true; u->smpTarget = 0; u->setPage (pg); return u; }
auto P = [] (int c, int r) { return std::pair<int,int> (c * 16 + 4, r * 8 + 4); };
int main()
{
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary); B.assign (std::istreambuf_iterator<char> (f), {});
    { Ui* u = mk ("Insert");
      u->mouseMove (11 * 16 + 4, 7 * 8 + 4); shot (*u, "a_Insert_From_hoch"); CHECK (u->statusButtons() == "Dec/Inc");
      u->mouseDown (11 * 16 + 4, 7 * 8 + 4, 1); u->mouseUp(); CHECK (u->inF1 == 10000);
      u->mouseMove (4 * 16 + 4, 8 * 8 + 4); shot (*u, "b_Insert_To_Label"); const long t0 = u->inGet (2); u->mouseDown (4 * 16 + 4, 8 * 8 + 4, -1); u->mouseUp(); CHECK (u->inGet (2) == t0 - 1);
      u->mouseMove (13 * 16 + 4, 9 * 8 + 4); shot (*u, "c_Insert_Level"); u->mouseDown (13 * 16 + 4, 9 * 8 + 4, -1); u->mouseUp(); CHECK (u->inLv1 == 27); std::printf ("F1 %ld T1 %ld\n", u->inF1, u->inGet (2));
      u->mouseMove (36 * 16 + 4, 7 * 8 + 4); u->mouseDown (36 * 16 + 4, 7 * 8 + 4, 1); u->mouseUp(); CHECK (u->inFd1 == 100); shot (*u, "d_Insert_Fade"); }
    { Ui* u = mk ("Mixing");
      u->mouseMove (26 * 16 + 4, 13 * 8 + 4); shot (*u, "e_Mixing_delay_Label"); u->mouseDown (26 * 16 + 4, 13 * 8 + 4, 1); u->mouseUp(); CHECK (u->inDelay == 1);
      u->mouseMove (33 * 16 + 4, 12 * 8 + 4); u->mouseDown (34 * 16 + 4, 12 * 8 + 4, 1); u->mouseUp(); CHECK (u->inFd4 == 10000);
      u->mouseMove (34 * 16 + 4, 12 * 8 + 4); shot (*u, "f_Mixing_Fade4"); }
    { Ui* u = mk ("Combine");
      u->mouseMove (25 * 16 + 4, 7 * 8 + 4); shot (*u, "g_Combine_Fade_Label");
      u->mouseMove (15 * 16 + 4, 11 * 8 + 4); u->mouseDown (15 * 16 + 4, 11 * 8 + 4, 1); u->mouseUp(); CHECK (u->inF2 == 1); shot (*u, "h_Combine_From2"); }
    std::printf (fails ? "imc: %d failures\n" : "imc: ok\n", fails);
}
