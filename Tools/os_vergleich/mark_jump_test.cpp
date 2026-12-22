#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <fstream>
#include <cstdio>
#define private public
#include "Source/Screen760/S760Ui.h"
#undef private
using namespace s760;
int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s line %d\n", #c, __LINE__); ++fails; } } while (0)
void shot (Ui& u, const std::string& n) { Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data());
  std::ofstream o ("/tmp/mk_" + n + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n"; for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); } }
int main()
{
    Ui u; u.go ("PerfPlay1"); Screen s; u.render (s);
    u.mouseDown (27 * 16 + 4, 3 * 8 + 4, -1); u.mouseUp(); CHECK (u.overlay == Ui::Overlay::Mark);
    u.mouseMove (200, 8 * 8 + 4); CHECK (u.hoverIdx == 1 && u.statusButtons() == "Set/---"); shot (u, "a");
    u.mouseMove (100, 8 * 8 + 4); CHECK (u.hoverIdx == -1);                 // the number does not react
    u.mouseDown (200, 8 * 8 + 4, -1); u.mouseUp(); CHECK (u.markAsk == 1); u.mouseMove (500, 120); shot (u, "b"); CHECK (u.statusButtons() == "---/---");
    u.mouseMove (250, 115); CHECK (u.statusButtons() == "Yes/---" && u.hidesPointer()); shot (u, "yes");
    u.mouseDown (350, 115, -1); u.mouseUp(); CHECK (u.markAsk == -1 && u.overlay == Ui::Overlay::Mark);           // No: back to the list
    u.mouseDown (200, 8 * 8 + 4, -1); u.mouseUp(); u.mouseDown (250, 115, -1); u.mouseUp();
    CHECK (u.overlay == Ui::Overlay::None && u.jumpList[1].first == "Perform Play 1" && u.jumpList[1].second == "PerfPlay1");
    u.go ("DiskSave"); u.render (s); u.mouseDown (32 * 16 + 4, 3 * 8 + 4, -1); u.mouseUp(); CHECK (u.overlay == Ui::Overlay::Jump);
    u.mouseMove (300, 8 * 8 + 4); CHECK (u.statusButtons() == "Jump/---"); u.mouseMove (300, 10 * 8 + 4); shot (u, "c"); u.mouseMove (300, 8 * 8 + 4);
    u.mouseDown (300, 8 * 8 + 4, -1); u.mouseUp(); CHECK (u.pageId == "PerfPlay1");
    const std::string t = u.sysText(); Ui w; w.sysFromText (t); CHECK (w.jumpList[1].second == "PerfPlay1");
    std::printf (fails ? "mark: %d failures\n" : "mark: ok\n", fails);
}
