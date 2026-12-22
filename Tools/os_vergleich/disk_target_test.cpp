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
static size_t nFiles (s760::Ui& u) { u.markAll (true); const size_t n = u.markedSrc().size(); u.markAll (false); return n; }
using namespace s760;
static int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)
static std::vector<uint8_t> rd (const std::string& p) { std::ifstream f (p, std::ios::binary); return std::vector<uint8_t> ((std::istreambuf_iterator<char> (f)), std::istreambuf_iterator<char>()); }
std::vector<std::vector<uint32_t>> shots;
void shot (Ui& u) { Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data()); shots.push_back (rgb); }
static int runLoad (Ui& u, std::function<void(int)> give)
{
    u.mouseDown (2 * 8 * 16 + 20, 24 * 8 + 2, -1); u.mouseUp();          // F3 Load
    if (u.ldSt == Ui::LdSt::Confirm) { u.mouseDown (200, 122, -1); u.mouseUp(); }   // Yes (clear)
    int g = 0;
    while (u.ldSt != Ui::LdSt::Idle && g++ < 20000) { u.tick (30); if (u.ldSt == Ui::LdSt::Please && u.diskImgs.find (u.ldDiskNo) == u.diskImgs.end()) give (u.ldDiskNo); }
    return g;
}
int main (int, char** argv)
{
    const std::string D = argv[1];
    {   // disk without volume: Volm 0 files, Pach lists the patches, load patch 1 with its partials and samples (disk 2 asked)
        Ui u; u.setFloppy ("L706_1.OUT", rd (D + "/L706_1.OUT"));
        CHECK (u.imgMsg.find ("No volume") == std::string::npos);
        u.setPage ("DiskLoad"); u.diskCd = 9;
        CHECK (nFiles (u) == 0);
        shot (u);
        u.tgSel = 2; const auto il = itemList (u.floppy.volumes[0], 2); std::printf ("L706_1 Pach files %zu first [%s] %.1f\n", nFiles (u), il[0].first.c_str(), il[0].second);
        CHECK (nFiles (u) == 1);
        u.mouseMove (100, 8 * 8 + 4); shot (u);
        u.mouseDown (100, 8 * 8 + 4, -1); u.mouseUp(); CHECK (u.diskMarks.get (0));
        int asked = 0;
        runLoad (u, [&] (int d) { ++asked; u.setFloppy ("L706_" + std::to_string (d + 1) + ".OUT", rd (D + "/L706_" + std::to_string (d + 1) + ".OUT")); });
        int cmp = 0; for (auto& s : u.memVol.samples) cmp += s.complete;
        std::printf ("  loaded: patches %zu partials %zu samples %zu complete %d asked %d\n", u.memVol.patchKey.size(), u.memVol.partials.size(), u.memVol.samples.size(), cmp, asked);
        CHECK (u.memVol.patchKey.size() == 1 && u.memVol.partials.size() == 6 && cmp == (int) u.memVol.samples.size() && asked == 1);
        CHECK (u.diskMarks == 0);
        u.tgSel = 4; std::printf ("  Samp files %zu\n", nFiles (u)); CHECK (nFiles (u) == 12);
        u.tgSel = 3; std::printf ("  Prtl files %zu\n", nFiles (u));
        u.tgSel = 2; u.mouseMove (5, 5); shot (u);
    }
    {   // S-760 disk: samples from block 5 -> complete
        Ui u; u.setFloppy ("L707_5.OUT", rd (D + "/L707_5.OUT")); int cmp = 0; for (auto& s : u.floppy.volumes[0].samples) cmp += s.complete;
        CHECK (cmp == 6);
        // the first word of sample 1 now comes from block 5
        const auto b = rd (D + "/L707_5.OUT"); const int16_t w = (int16_t) (b[0x1f800 + 5 * 9216] | (b[0x1f800 + 5 * 9216 + 1] << 8));
        CHECK (! u.floppy.volumes[0].samples[0].pcm.empty() && u.floppy.volumes[0].samples[0].pcm[0] == w);
    }
    {   // 2-disk set L707_1/2 with Volm: sample over the disk end
        Ui u; u.setFloppy ("L707_1.OUT", rd (D + "/L707_1.OUT")); u.setPage ("DiskLoad"); u.diskCd = 9; u.diskMarks = 1;
        int asked = 0;
        runLoad (u, [&] (int d) { ++asked; u.setFloppy ("L707_" + std::to_string (d + 1) + ".OUT", rd (D + "/L707_" + std::to_string (d + 1) + ".OUT")); });
        int cmp = 0; for (auto& s : u.memVol.samples) cmp += s.complete;
        std::printf ("L707 set: samples %zu complete %d asked %d\n", u.memVol.samples.size(), cmp, asked);
        CHECK (cmp == 21 && asked == 1);
    }
    {   // L701 (SYS-772): unchanged
        Ui u; u.setFloppy ("L701_1.OUT", rd (D + "/L701_1.OUT")); u.setPage ("DiskLoad"); u.diskCd = 9; u.diskMarks = 1;
        runLoad (u, [&] (int d) { u.setFloppy ("L701_" + std::to_string (d + 1) + ".OUT", rd (D + "/L701_" + std::to_string (d + 1) + ".OUT")); });
        int cmp = 0; for (auto& s : u.memVol.samples) cmp += s.complete;
        std::printf ("L701 set: samples %zu complete %d\n", u.memVol.samples.size(), cmp); CHECK (cmp == 34);
    }
    {   // PaPM: only the parameters
        Ui u; u.setFloppy ("L706_3.OUT", rd (D + "/L706_3.OUT")); u.setPage ("DiskLoad"); u.diskCd = 9; u.diskMarks = 1; runLoad (u, [&] (int) {});
        const size_t np = u.memVol.patchKey.size(), ns = u.memVol.samples.size();
        u.tgSel = 6; u.diskMarks = 1; u.mouseDown (2 * 8 * 16 + 20, 24 * 8 + 2, -1); u.mouseUp(); if (u.ldSt == Ui::LdSt::Confirm) { u.mouseDown (420, 122, -1); u.mouseUp(); }   // No: append
        int g = 0; while (u.ldSt != Ui::LdSt::Idle && g++ < 20000) u.tick (30);
        std::printf ("PaPM: patches %zu -> %zu samples %zu -> %zu st %d\n", np, u.memVol.patchKey.size(), ns, u.memVol.samples.size(), (int) u.ldSt);
        CHECK (u.memVol.samples.size() == ns);
    }

    std::ofstream o ("/tmp/t59.ppm", std::ios::binary); o << "P6\n640 " << 200 * shots.size() << "\n255\n";
    for (auto& r : shots) for (uint32_t cc : r) { char q[3] = { (char) (cc >> 16), (char) (cc >> 8), (char) cc }; o.write (q, 3); }
    std::printf (fails ? "t59: %d FAILED\n" : "t59: all checks passed\n", fails);
    return fails ? 1 : 0;
}
