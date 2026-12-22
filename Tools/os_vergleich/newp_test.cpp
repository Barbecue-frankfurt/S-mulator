#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <fstream>
#include <iterator>
#include <cstdio>
#include <cassert>
#define private public
#include "Source/Screen760/S760Ui.h"
#undef private
using namespace s760;
static void shot (Ui& u, const std::string& n)
{
    Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data());
    std::ofstream o ("/tmp/np_" + n + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n";
    for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); }
}
int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s line %d\n", #c, __LINE__); ++fails; } } while (0)
int main()
{
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary);
    std::vector<uint8_t> b ((std::istreambuf_iterator<char> (f)), {});
    Ui u; u.setFloppy ("L701_1.OUT", b); u.memVol = u.floppy.volumes[0]; u.memLoaded = true;
    u.setPage ("PerfPlay1");
    for (int p = 0; p < 16; ++p) if (p < 16) { u.part[p].patch = u.memVol.perfMaps.empty() ? -1 : u.memVol.perfMaps[0].patch[p]; }
    u.mx = u.my = -1;
    for (int pg = 1; pg <= 6; ++pg)
    {
        u.mouseDown (448 + 32 * (pg - 1) + 10, 43, -1); u.mouseUp();
        CHECK (u.ppPage == pg); CHECK (u.title() == "Perform Play " + std::to_string (pg));
        u.mx = 26 * 16 + 4; u.my = 7 * 8 + 3; shot (u, "pp" + std::to_string (pg));
    }
    // page 3: octave of part 1's patch +1 (right click = Inc)
    u.mouseDown (448 + 64 + 10, 43, -1); u.mouseUp();
    const int pt = u.part[0].patch; CHECK (pt >= 0);
    const int o0 = u.mem().patchInfo[(size_t) pt].octave;
    u.mouseDown (26 * 16, 7 * 8 + 3, 1); u.mouseUp();
    CHECK (u.mem().patchInfo[(size_t) pt].octave == std::min (2, o0 + 1)); CHECK (u.pageId == "PerfPlay1");
    // Copy patch 1
    u.mouseDown (448 + 10, 43, -1); u.mouseUp();
    u.go ("@Copy"); CHECK (u.overlay == Ui::Overlay::Init && u.initCmd == 1);
    u.initTg = 2; u.initCur = 0; const size_t np = u.mem().patchNames.size(); const std::string n0 = u.mem().patchNames[0];
    u.mx = 260; u.my = 178; shot (u, "copy");
    u.copyExec();
    CHECK (u.mem().patchNames.size() == np + 1);
    CHECK (u.mem().patchNames.back().substr (0, 14) == (n0 + std::string (16, ' ')).substr (0, 14) && u.mem().patchNames.back().substr (14, 2) == "AA");
    u.copyExec(); CHECK (u.mem().patchNames.back().substr (14, 2) == "AB");
    // Delete: the two copies (their partials are shared with patch 1 -> kept)
    const size_t npr = u.mem().partials.size(), nsm = u.mem().samples.size();
    u.go ("@Delete"); u.initTg = 2; u.initMarks.set (np); u.initMarks.set (np + 1);
    u.mouseDown (260, 178, -1); u.mouseUp(); CHECK (u.initAsk);
    u.mx = 230; u.my = 130; shot (u, "delask");
    u.mouseDown (230, 130, -1); u.mouseUp(); CHECK (! u.initAsk);
    CHECK (u.mem().patchNames.size() == np); CHECK (u.mem().partials.size() == npr); CHECK (u.mem().samples.size() == nsm);
    // Delete patch 1: its own partials / samples go, references shift
    const int before = (int) u.mem().patchNames.size();
    u.initMarks.reset(); u.initCur = 0; u.initTg = 2; u.deleteExec();
    CHECK ((int) u.mem().patchNames.size() == before - 1);
    for (const auto& pk : u.mem().patchKey) for (int k : pk) CHECK (k < (int) u.mem().partials.size());
    for (const auto& pr : u.mem().partials) for (int k = 0; k < 4; ++k) CHECK (pr.smp[k] < (int) u.mem().samples.size());
    for (const auto& pm : u.mem().perfMaps) for (int p = 0; p < 16; ++p) CHECK (pm.patch[p] < (int) u.mem().patchNames.size());
    std::printf ("partials %zu -> %zu, samples %zu -> %zu\n", npr, u.mem().partials.size(), nsm, u.mem().samples.size());
    u.overlay = Ui::Overlay::None;
    // Disk pages
    for (const char* id : { "DiskSaveSys", "DiskOptimize", "DiskConvert" }) { u.setPage (id); u.mx = 100; u.my = 9 * 8 + 3; shot (u, id); }
    u.setPage ("DiskOptimize"); u.mouseDown (100, 9 * 8 + 3, -1); u.mouseUp(); CHECK (u.optMarks == 1);
    u.go ("@CD"); CHECK (u.svSt == Ui::SvSt::CantExec); u.mx = 300; u.my = 100; shot (u, "cd");
    std::printf (fails ? "newp: %d failures\n" : "newp: ok\n", fails);
}
