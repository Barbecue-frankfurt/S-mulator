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
// every window: a right click OUTSIDE closes it, a right click on an empty place inside does not (user 15.12. 17:03 / 17:04)
int main (int, char** argv) { std::ifstream f (argv[1], std::ios::binary); std::vector<uint8_t> B ((std::istreambuf_iterator<char> (f)), {});
 struct C { const char* page; Ui::Overlay ov; int extra; const char* nm; };
 const C cs[] = { { "PatchCommon", Ui::Overlay::TabMenu, 6, "Command menu" }, { "PatchCommon", Ui::Overlay::TabMenu, 1, "Tab menu" }, { "PatchCommon", Ui::Overlay::Jump, 0, "Jump" }, { "PatchCommon", Ui::Overlay::Mark, 0, "Mark" },
                  { "PatchCommon", Ui::Overlay::VolInfo, 0, "VolInfo" }, { "PerfPlay", Ui::Overlay::PartMap, 0, "PartMap" }, { "PerfPlay", Ui::Overlay::SoloMute, 0, "SoloMute" }, { "PatchCommon", Ui::Overlay::Init, 0, "Initialize" },
                  { "PartialCommon", Ui::Overlay::Cmd, 2, "Template" }, { "Sampling", Ui::Overlay::Cmd, 3, "Set Stereo" }, { "PatchCommon", Ui::Overlay::Cmd, 1, "Rename" }, { "DiskLoad", Ui::Overlay::SelectDrive, 0, "Select Drive" },
                  { "DiskLoad", Ui::Overlay::FileInfo, 0, "FileInfo" }, { "DiskLoad", Ui::Overlay::SelectTarget, 0, "Select Target" }, { "DiskLoad", Ui::Overlay::SelectVolId, 0, "Select Volume ID" } };
 int bad = 0;
 for (const auto& c : cs)
 {
     auto mk = [&] (Ui& u) { u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.selectPerf (0); u.smpTarget = 24; u.go (c.page);
       u.overlay = c.ov; if (c.ov == Ui::Overlay::TabMenu) u.menuTab = c.extra; if (c.ov == Ui::Overlay::Cmd) { u.cmdKind = c.extra; if (c.extra == 3) { u.cmdSrc1 = 24; u.cmdSrc2 = 23; } } };
     Ui u; mk (u);
     int x, y, w, h; u.menuRect (x, y, w, h);
     bool okIn = false, okOut = false;
     { Ui v; mk (v); v.mouseMove (x + 12, y + h - 6); v.mouseDown (x + 12, y + h - 6, 1); v.mouseUp(); okIn = v.overlay != Ui::Overlay::None; }
     { Ui v; mk (v); v.mouseMove (4, 196); v.mouseDown (4, 196, 1); v.mouseUp(); okOut = v.overlay == Ui::Overlay::None; }
     std::printf ("%-18s inside %s  outside %s\n", c.nm, okIn ? "stays " : "CLOSES", okOut ? "closes" : "STAYS");
     if (! okIn || ! okOut) ++bad;
 }
 std::printf ("rclose: %d windows wrong\n", bad); }
