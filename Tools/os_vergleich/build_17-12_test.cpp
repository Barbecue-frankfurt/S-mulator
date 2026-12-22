// items 52-55 (17.12.): Load Wave confirmation + !!Complete, TVF/TVA mouse-over, partial/patch/sample follow, Sampling keys after a take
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
int bad = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %d: %s\n", __LINE__, #c); ++bad; } } while (0)
int main (int, char** argv) { std::ifstream f (argv[1], std::ios::binary); std::vector<uint8_t> B ((std::istreambuf_iterator<char> (f)), {});
 auto fresh = [&] (Ui& u) { u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.ldIntSec = 300; u.selectPerf (0); };
 { Ui u; fresh (u); u.go ("LoadWave"); std::vector<std::vector<float>> ch (2, std::vector<float> (4800, 0.1f)); u.setWave (true, "a.wav", ch, 48000);
   const int ns = u.mem().nSample;
   u.mouseDown (2 * 128 + 40, 195, -1); CHECK (u.wvAsk && u.ldDialog()); CHECK ((int) u.mem().nSample == ns);
   u.mouseDown (5, 5, 1); CHECK (u.wvAsk);                                     // right click: stays
   u.mouseDown (330, 122, -1); CHECK (! u.wvAsk); CHECK ((int) u.mem().nSample == ns + 2); CHECK (u.wvDone);   // No: added
   u.tick (1600); CHECK (! u.wvDone);
   u.mouseDown (2 * 128 + 40, 195, -1); u.mouseDown (200, 122, -1); CHECK (u.mem().nSample == 2 && u.mem().partials.size() == 1 && u.mem().patchKey.size() == 1);   // Yes: cleared first
   u.mouseDown (2 * 128 + 40, 195, -1); const int n2 = u.mem().nSample; u.mouseDown (420, 122, -1); CHECK (! u.wvAsk && (int) u.mem().nSample == n2);   // Cancel
 }
 { Ui u; fresh (u); u.go ("PartialTVF"); u.mouseMove (5, 5); Screen a; u.render (a); u.mouseMove (10 * 16, 8 * 8 + 4); Screen b; u.render (b);
   CHECK (b.at (20, 8 * 8 + 1) == White && a.at (20, 8 * 8 + 1) != White);
   u.mouseMove (5 * 16, 21 * 8 + 4); Screen c; u.render (c); CHECK (c.at (4 * 16 + 1, 21 * 8 + 1) == White);
   u.go ("PartialTVA"); u.mouseMove (10 * 16, 13 * 8 + 4); Screen d; u.render (d); CHECK (d.at (20, 13 * 8 + 1) == White); }
 { Ui u; fresh (u); u.go ("PartialTVF"); u.curPartial = 4; u.go ("PartialQS"); CHECK (u.curPartial == 4); u.go ("PartialLFO"); CHECK (u.curPartial == 4);
   u.go ("PatchQS"); u.curPatch = 0; u.stepPartial (1); CHECK (u.curPatch == 1); u.go ("PatchSplit"); CHECK (u.curPatch == 1); }
 { Ui u; fresh (u); u.go ("Sampling"); u.sampSt = Ui::SampSt::Done; u.smpMarks = 0; Screen s; u.render (s);
   CHECK (u.shownKeys.size() == 5 && u.shownKeys[0] == "\001Point" && u.shownKeys[4] == "End");
   u.lastStore.valid = true; u.lastStore.slot0 = 3; u.mouseDown (4 * 128 + 40, 195, -1); CHECK (u.smpTarget == 3);   // End: the recorded sample stays selected
   u.sampSt = Ui::SampSt::Done; u.mouseDown (2 * 128 + 40, 195, -1); CHECK (u.smpTarget == -1); }   // Next: free place
 std::printf ("b1712: %d wrong\n", bad); return bad != 0; }
