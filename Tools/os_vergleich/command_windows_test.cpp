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
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL line %d: %s\n", __LINE__, #c); ++bad; } } while (0)
int main (int, char** argv) { std::ifstream f (argv[1], std::ios::binary); std::vector<uint8_t> B ((std::istreambuf_iterator<char> (f)), {});
 int bad = 0;
 auto mk = [&] (Ui& u, const char* id) { u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.selectPerf (0); u.smpTarget = 24; u.go (id); };
 {   // Rename Partials (photos 16:14 / 16:28): AA..AE, status
     Ui u; mk (u, "PatchCommon"); u.go ("@Rename"); u.mouseMove (260, 139); CHECK (u.statusButtons() == "Yes/---");
     u.mouseMove (600, 180); CHECK (u.statusButtons() == "---/---");
     u.mouseDown (260, 139, -1); u.mouseUp(); CHECK (u.overlay == Ui::Overlay::None);
     CHECK (u.mem().partials[0].name == "MLT:Rc Tn SAX AA" && u.mem().partials[4].name == "MLT:Rc Tn SAX AE");
 }
 {   // Template: preset closes, arrow registers + closes, User Set name (photos 16:34 / 16:42)
     Ui u; mk (u, "PartialCommon"); u.curPartial = 4; u.go ("@Template");
     u.mouseMove (585, 11 * 8 + 4); CHECK (u.statusButtons() == "Set/---");
     u.mouseDown (585, 11 * 8 + 4, -1); u.mouseUp(); CHECK (u.overlay == Ui::Overlay::None && u.tplUser[0].used);
     u.go ("@Template"); u.mouseMove (400, 12 * 8 + 4); CHECK (u.statusButtons() == "Select/-");
     u.mouseDown (100, 13 * 8 + 4, -1); u.mouseUp(); CHECK (u.overlay == Ui::Overlay::None && u.mem().partials[4].tvaL[1] == 80);
 }
 {   // Set Stereo/Mono (photos 16:48 - 17:00)
     Ui u; mk (u, "Sampling"); u.go ("@Stereo"); CHECK (u.cmdSrc1 == 24 && u.cmdSrc2 == 23);
     CHECK (u.smtIsPair (23));                                                   // 0x7f + L / R of the disk data
     u.mouseMove (300, 84); CHECK (u.statusButtons() == "Dec/Inc");
     u.mouseMove (24, 84); CHECK (u.statusButtons() == "List/Name");
     u.mouseMove (80, 52); CHECK (u.statusButtons() == "Exit/Exit");
     u.mouseDown (250, 124, -1); u.mouseUp(); CHECK (u.cmdAsk == 1);
     u.mouseMove (240, 131); CHECK (u.statusButtons() == "Yes/---");
     u.mouseDown (240, 131, -1); u.mouseUp(); CHECK (u.cmdMsg == "Complete" && u.overlay == Ui::Overlay::Cmd);
     std::string n1 = u.mem().samples[24].name, n2 = u.mem().samples[23].name;
     while (! n1.empty() && n1.back() == ' ') n1.pop_back(); while (! n2.empty() && n2.back() == ' ') n2.pop_back();
     std::printf ("n1 [%s] n2 [%s] %zu\n", n1.c_str(), n2.c_str(), n2.size()); CHECK (n1 == "MLT:Rc Ind Sn" && n2.size() == 16 && n2.back() == 'L');
     u.mouseDown (20, 84, -1); u.mouseUp(); CHECK (u.selSample && u.smpFor == 30);
     u.mouseDown (150, 180, -1); u.mouseUp(); CHECK (! u.selSample && u.cmdSrc1 == u.freeSlotIdx());
     u.mouseDown (600, 180, 1); u.mouseUp(); CHECK (u.overlay == Ui::Overlay::None);
 }
 std::printf (bad ? "cmdwin: %d failures\n" : "cmdwin: ok\n", bad); }
