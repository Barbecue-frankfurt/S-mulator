#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <fstream>
#include <iterator>
#include <cstdio>
#include <cmath>
#define private public
#include "Source/Screen760/S760Ui.h"
#undef private
using namespace s760;
int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s line %d\n", #c, __LINE__); ++fails; } } while (0)
static std::vector<uint8_t> B;
static Ui* mk (const std::string& id) { Ui* u = new Ui; u->setFloppy ("L701_1.OUT", B); u->memVol = u->floppy.volumes[0]; u->memLoaded = true; u->selectPerf (0); u->smpTarget = 0; u->go (id); u->mouseMove (5, 190); Screen s; u->render (s); return u; }
static int keyX (Ui& u, int k) { for (int px = 0; px < 640; px += 4) if (u.keyAt (px, 196) == k) return px; return -1; }
static void key (Ui& u, int k, int dir = -1) { Screen s; u.render (s); u.mouseDown (keyX (u, k), 196, dir); u.mouseUp(); u.render (s); }
int main (int, char** argv)
{
    std::ifstream f (argv[1], std::ios::binary); B.assign ((std::istreambuf_iterator<char> (f)), {});
    {   // SMT stereo: make samples 0/1 a pair, click *[1]
        Ui& u = *mk ("PartialSMT"); auto& v = u.memVol; v.samples[1].name = "TST:Piano C4  -R"; v.samples[0].name = "TST:Piano C4  -L";
        CHECK (u.smtIsPair (0)); u.curPartial = 0; auto& pa = v.partials[0]; pa.smp[0] = 5; pa.smp[1] = -1;
        u.mouseDown (2 * 16 + 4, 8 * 8 + 4, -1); u.mouseUp(); CHECK (pa.smp[0] == 0 && pa.smp[1] == 1);
        key (u, 1); CHECK (u.smtStereo);
        int lo, hi; int* p = u.envRef (76, lo, hi); CHECK (p); u.setEnv (76, 50); CHECK (pa.slotLevel[0] == 50 && pa.slotLevel[1] == 50);   // level of component 1 -> 2
        u.setEnv (64, 3); CHECK (pa.tune[0] / 100 == 3 && pa.tune[1] == pa.tune[0]);
    }
    {   // Global only from Patch / Perform
        Ui& u = *mk ("PerfPlay1"); u.overlay = Ui::Overlay::TabMenu; u.menuTab = 2; Screen s; u.render (s);
        int y = -1; for (int yy = 0; yy < 200; ++yy) if (u.itemAt (300, yy) == 3) { y = yy; break; } CHECK (y >= 0);
        u.mouseDown (300, y, -1); u.mouseUp(); CHECK (u.pageId == "PartialTVA" && ! u.partFromPatch);
        key (u, 0); CHECK (! u.partGlobal);
        u.go ("PatchCommon"); u.go ("PartialTVA"); CHECK (u.partFromPatch); key (u, 0); CHECK (u.partGlobal);
    }
    {   // Key On Mode on Truncate
        Ui& u = *mk ("Truncate"); CHECK (u.shownKeys.size() > 1); std::printf ("truncate F2 label: %s\n", u.shownKeys[1].c_str() + 1);
        key (u, 1); CHECK (u.pkIdx == 1 && u.mem().keyOnMode == 1); key (u, 1); key (u, 1); key (u, 1); CHECK (u.mem().keyOnMode == 5);   // KeyF-T
        u.go ("TimeStretch"); CHECK (u.pkIdx == 0 && u.mem().keyOnMode == 0);
    }
    {   // Rate Convert Correct on a synthetic 440 Hz sine
        Ui& u = *mk ("RateConvert"); auto& sm = u.memVol.samples[0]; sm.fcode = 1; sm.pcm.resize (44100); for (size_t i = 0; i < sm.pcm.size(); ++i) sm.pcm[i] = (int16_t) (12000 * std::sin (2 * M_PI * 440.0 * i / 44100.0)); sm.susS = 1000; sm.susE = 40000;
        key (u, 0); std::printf ("correct: note %d cent %d\n", u.rcDetNote, u.rcDetCent); CHECK (u.rcDetNote == 69 && std::abs (u.rcDetCent) <= 2);
    }
    {   // MoveSet on Patch Q-Sampling
        Ui& u = *mk ("PatchQS"); u.curPatch = 0; u.qsNote = 60; u.qsPendKey = -1; u.qsSync(); int pi, pt, lo, hi; CHECK (u.qsData (pi, pt, lo, hi) && pt >= 0);
        u.qsLo = 60; u.qsHi = 64; key (u, 1);
        int c = 0; for (int n = 21; n <= 108; ++n) if (u.mem().patchKey[(size_t) pi][(size_t) (n - 21)] == pt) ++c; CHECK (c == 5);
    }
    {   // Auto Trun/Norm: normalize a quiet sample
        Ui& u = *mk ("AutoTrunNorm"); auto& sm = u.memVol.samples[0]; for (auto& x : sm.pcm) x = (int16_t) (x / 8); u.atnMode = 2; u.atnMarks.set (0); key (u, 4);
        int pk = 0; for (auto x : sm.pcm) pk = std::max (pk, std::abs ((int) x)); std::printf ("normalize peak %d\n", pk); CHECK (pk >= 32000);
    }
    {   // Command menu per mode + Rename Partials + Set Stereo + Template
        Ui& u = *mk ("PatchCommon"); CHECK (u.menuOf (6).items[5].second == std::string ("@Rename"));
        u.go ("@Rename"); CHECK (u.overlay == Ui::Overlay::Cmd); u.mouseDown (130, 178, -1); u.mouseUp();
        const auto& v = u.mem(); bool all = true; for (auto k : v.patchKey[0]) if (k >= 0) all = all && v.partials[(size_t) k].name.compare (0, v.patchNames[0].size(), v.patchNames[0]) == 0; CHECK (all);
        u.go ("LoopSmooth"); CHECK (u.menuOf (6).items[3].second == std::string ("@Stereo"));
        u.go ("@Stereo"); u.cmdSrc1 = 2; u.cmdSrc2 = 3; u.memVol.samples[3].pcm = u.memVol.samples[2].pcm;
        u.mouseDown (380, 124, -1); u.mouseUp(); CHECK (u.cmdAsk == 2); u.mouseDown (240, 131, -1); u.mouseUp(); CHECK (u.smtIsPair (2));     // Stereo, Yes (photo layout 15.12.)
        u.cmdSrc1 = 2; u.mouseDown (250, 124, -1); u.mouseUp(); CHECK (u.cmdAsk == 1); u.mouseDown (240, 131, -1); u.mouseUp(); CHECK (! u.smtIsPair (2));   // Yes of the confirmation (photos 16:49)
        u.go ("PartialTVA"); u.go ("@Template"); u.curPartial = 0; u.mouseDown (6 * 16 + 4, 13 * 8 + 4, -1); u.mouseUp(); CHECK (u.mem().partials[0].tvaL[1] == 80 && u.mem().partials[0].tvaL[3] == 110);   // Brass / Wind (Adv. 7-21)
    }
    {   // Volume Dump FD: Save slot 1, clear memory, Load
        Ui& u = *mk ("DiskVolDump"); u.mouseDown (100, 8 * 8 + 4, -1); u.mouseUp(); key (u, 0); CHECK (u.vdUsed & 1);
        const size_t ns = u.memVol.samples.size(); u.memVol = DiskVolume(); key (u, 2); CHECK (u.memVol.samples.size() == ns);
    }
    {   // Disk Utility messages, VolInfo on Perform EQ
        Ui& u = *mk ("DiskUtility"); key (u, 0); CHECK (u.svSt == Ui::SvSt::CantExec && u.dlgHead == "Complete.");
        Ui& w = *mk ("PerfEQ"); key (w, 4); CHECK (w.overlay == Ui::Overlay::VolInfo);
    }
    std::printf (fails ? "newfn: %d failures\n" : "newfn: ok\n", fails);
}
