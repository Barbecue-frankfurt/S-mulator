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
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); return 1; } } while (0)
int main (int, char** argv) { std::ifstream f (argv[1], std::ios::binary); std::vector<uint8_t> B ((std::istreambuf_iterator<char> (f)), {});
 auto mk = [&] (const char* id) { auto* u = new Ui; u->setFloppy ("L701_1.OUT", B); u->memVol = u->floppy.volumes[0]; u->memLoaded = true; u->selectPerf (0); u->smpTarget = 24; u->curPartial = 4; u->go (id); u->mouseMove (5, 150); return u; };
 { Ui& u = *mk ("PatchCommon"); CHECK (u.menuOf (6).items.size() == 6 && std::string (u.menuOf (6).items[5].first) == "Rename Partials"); }
 { Ui& u = *mk ("Sampling"); CHECK (u.menuOf (6).items.size() == 4 && std::string (u.menuOf (6).items[3].first) == "Set Stereo/Mono"); }
 { Ui& u = *mk ("PartialCommon"); CHECK (std::string (u.menuOf (6).items[5].first) == "Template");
   u.go ("@Template"); CHECK (u.overlay == Ui::Overlay::Cmd && u.cmdKind == 2);
   u.mouseMove (100, 14 * 8 + 4); u.mouseDown (100, 14 * 8 + 4, -1);                 // Compress
   const auto& pa = u.mem().partials[4]; CHECK (pa.tvaT[2] == 5 && pa.tvaL[3] == 48 && pa.tvfMode == -1 && pa.tvfCut == 70 && pa.tvfRes == 20 && pa.tvaL[0] == 0);
   u.go ("@Template"); u.mouseDown (36 * 16 + 4, 11 * 8 + 4, -1); CHECK (u.tplUser[0].used && u.tplUser[0].tva[12] == 48);   // arrow: User Set 1
   u.mouseDown (5, 195, -1); CHECK (u.overlay == Ui::Overlay::None); }
 { Ui& u = *mk ("Sampling"); u.go ("@Stereo"); CHECK (u.cmdKind == 3 && u.cmdSrc1 == 24 && u.cmdSrc2 == 23); }
 std::printf ("cmdmenu: ok\n"); }
