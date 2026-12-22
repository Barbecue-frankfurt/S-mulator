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
int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s line %d\n", #c, __LINE__); ++fails; } } while (0)
static int kx (int k) { return 16 * (1 + 8 * k) + 20; }   // F-key x (GUESS: 5 keys of 8 cells)
int main (int, char** argv)
{
    std::ifstream f (argv[1], std::ios::binary); std::vector<uint8_t> B ((std::istreambuf_iterator<char> (f)), {});
    auto mk = [&] { auto* u = new Ui; u->setFloppy ("L701_1.OUT", B); u->memVol = u->floppy.volumes[0]; u->memLoaded = true; u->selectPerf (0); return u; };
    Screen s;
    auto key = [&] (Ui& u, int k) { int x = -1; for (int px = 0; px < 640; px += 4) if (u.keyAt (px, 24 * 8 + 4) == k) { x = px; break; } CHECK (x >= 0); u.mouseDown (x, 24 * 8 + 4, -1); u.mouseUp(); u.render (s); };
    {   // Listen Delete: Start, play key 60 on part 1, Stop, Exec, Sounded, No
        Ui& u = *mk(); u.go ("ListenDelete"); u.render (s);
        const int pt = u.part[0].patch; int before = 0; for (auto k : u.mem().patchKey[(size_t) pt]) before += k >= 0;
        key (u, 2); CHECK (u.dlSt == 1);
        const uint8_t on[3] = { (uint8_t) (0x90 | (u.part[0].ch - 1)), 60, 100 }; u.midiIn (on, 3);
        key (u, 2); CHECK (u.dlSt == 2); key (u, 2); CHECK (u.dlSt == 3); key (u, 1); CHECK (u.dlSt == 4); key (u, 2); CHECK (u.dlSt == 5);
        int after = 0; for (auto k : u.mem().patchKey[(size_t) pt]) after += k >= 0;
        std::printf ("listen delete: patch %d keys %d -> %d\n", pt, before, after); CHECK (after == 1 && u.mem().patchKey[(size_t) pt][39] >= 0);
        int other = 0; for (auto k : u.mem().patchKey[(size_t) (pt == 0 ? 1 : 0)]) other += k >= 0; CHECK (other > 0);    // Sounded: untouched patch stays
    }
    {   // Quick Load: register patch 2 of the IMG, F3 Load
        Ui& u = *mk(); u.memVol = DiskVolume(); u.memLoaded = true; u.diskCd = 9; u.go ("QuickLoad"); u.qlTarget = 2; u.render (s);
        const auto e = u.qsEntries(); CHECK (e.size() > 2); u.qlList[2][0] = e[2]; u.qlCur = 0;
        key (u, 2); std::printf ("quick load: patches %zu partials %zu samples %zu msg %s\n", u.memVol.patchKey.size(), u.memVol.partials.size(), u.memVol.samples.size(), u.qlMsg.c_str());
        CHECK (u.memVol.patchKey.size() == 1 && ! u.memVol.samples.empty() && u.qlMsg == "Complete");
        u.qlTarget = 0; u.qlList[0][0] = u.qsEntries()[0]; key (u, 2); CHECK (u.memVol.patchKey.size() > 1);
    }
    {   // MIDI Filter / EQ per performance + Copy
        Ui& u = *mk(); if (u.memVol.perfMaps.size() < 2) { u.memVol.perfMaps.push_back (u.memVol.perfMaps[0]); u.memVol.perfNames.push_back ("TST:Second Perf "); } if (u.mem().perfMaps.size() >= 2) { u.mfv[1][0] = 0; u.eqHg[0] = 5; u.selectPerf (1); CHECK (u.mfv[1][0] == 1 && u.eqHg[0] == 0); u.selectPerf (0); CHECK (u.mfv[1][0] == 0 && u.eqHg[0] == 5);
          u.cmMark[1] = true; u.cmDst = 2; u.cmCopy(); u.selectPerf (1); CHECK (u.eqHg[0] == 5 && u.mfv[1][0] == 1); } else std::printf ("only one perf\n");
    }
    {   // LoadPRM / SavePRM
        Ui& u = *mk(); std::string saved; u.onSysSave = [&] (const std::string& t) { saved = t; }; u.go ("SysLDSV"); u.render (s);
        u.sys.tune = 12; key (u, 2); CHECK (! saved.empty() && u.sysBackup == saved); u.sys.tune = -7; key (u, 0); CHECK (u.sys.tune == 12);
        Ui w; w.sysFromText (saved); CHECK (w.sys.tune == 12);
    }
    {   // Partial Edit Mode Global
        Ui& u = *mk(); u.curPatch = 0; u.go ("PartialTVA"); u.render (s); key (u, 0); CHECK (u.partGlobal);
        std::set<int> used; for (auto k : u.mem().patchKey[0]) if (k >= 0) used.insert (k);
        u.curPartial = *used.begin(); u.render (s);
        int lo, hi; int* p = nullptr; int id = -1; for (int i = 0; i < 400 && ! p; ++i) { p = u.envRef (i, lo, hi); if (p) id = i; }
        if (p && used.size() > 1) { const int nv = *p == lo ? lo + 1 : lo; u.setEnv (id, nv); int same = 0; for (int q : used) { u.curPartial = q; int* r = u.envRef (id, lo, hi); same += r && *r == nv; } std::printf ("global: %d of %zu partials\n", same, used.size()); CHECK (same == (int) used.size()); }
    }
    {   // Sample dump: SysEx out
        Ui& u = *mk(); std::vector<std::vector<uint8_t>> out; u.onMidi = [&] (const uint8_t* m, int n) { out.emplace_back (m, m + n); }; u.sys.srcSmp = 0; u.sysStartDump (3);
        for (int i = 0; i < 100000 && u.sysDump; ++i) u.sysDumpTick (50);
        std::printf ("sample dump: %zu messages, first F0 7E? %d\n", out.size(), ! out.empty() && out[0][0] == 0xf0 && out[0][1] == 0x7e); CHECK (out.size() > 2 && out[0][1] == 0x7e);
        out.clear(); u.sysStartDump (1); for (int i = 0; i < 100000 && u.sysDump; ++i) u.sysDumpTick (50);
        std::printf ("volume dump: %zu DT1 messages, Roland %d\n", out.size(), ! out.empty() && out[0][1] == 0x41); CHECK (out.size() > 10 && out[0][1] == 0x41);
    }
    std::printf (fails ? "ufn: %d failures\n" : "ufn: ok\n", fails);
}
