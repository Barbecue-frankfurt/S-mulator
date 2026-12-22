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
static int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)
static std::vector<uint8_t> rd (const std::string& p) { std::ifstream f (p, std::ios::binary); return std::vector<uint8_t> ((std::istreambuf_iterator<char> (f)), std::istreambuf_iterator<char>()); }
std::vector<std::vector<uint32_t>> shots;
void shot (Ui& u) { Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data()); shots.push_back (rgb); }
int main (int, char** argv)
{
    const std::string D = argv[1];
    Ui u; u.setFloppy ("D50_1.IMG", rd (D + "/D50_1.IMG"));
    CHECK (u.floppy.volumes[0].perDisk == 66 && u.floppy.volumes[0].setDisks == 4);
    u.setPage ("DiskLoad"); u.diskCd = 9; u.mouseMove (5, 5); shot (u);
    u.diskMarks = 1; std::vector<int> asked;
    u.mouseDown (2 * 8 * 16 + 20, 24 * 8 + 2, -1); u.mouseUp(); if (u.ldSt == Ui::LdSt::Confirm) { u.mouseDown (200, 122, -1); u.mouseUp(); }
    int g = 0; bool shotPlease = false;
    while (u.ldSt != Ui::LdSt::Idle && g++ < 20000) { u.tick (30); if (u.ldSt == Ui::LdSt::Please && u.diskImgs.find (u.ldDiskNo) == u.diskImgs.end()) { if (! shotPlease && u.ldDiskNo == 2) { shot (u); shotPlease = true; } asked.push_back (u.ldDiskNo); u.setFloppy ("D50_" + std::to_string (u.ldDiskNo + 1) + ".IMG", rd (D + "/D50_" + std::to_string (u.ldDiskNo + 1) + ".IMG")); } }
    int cmp = 0; for (auto& s : u.memVol.samples) cmp += s.complete;
    std::printf ("D-50 bank: asked"); for (int a : asked) std::printf (" %d", a + 1); std::printf (" | samples %zu complete %d patches %zu\n", u.memVol.samples.size(), cmp, u.memVol.patchKey.size());
    CHECK (cmp == 16 && asked.size() == 3);
    // the sample over the end of disk 1 (S4: disk 1 blocks 58-65 + disk 2 blocks 0-3): last word of block 8 of S4 equals disk 2 block 0
    const auto b2 = rd (D + "/D50_2.IMG"); const auto& s4 = u.memVol.samples[3];
    const int16_t w = (int16_t) (b2[0x1f800] | (b2[0x1f801] << 8));
    CHECK (s4.pcm.size() > 8 * 4608 && s4.pcm[8 * 4608] == w);
    u.tgSel = 4; u.mouseMove (5, 5); shot (u);
    std::ofstream o ("/tmp/d50.ppm", std::ios::binary); o << "P6\n640 " << 200 * shots.size() << "\n255\n";
    for (auto& r : shots) for (uint32_t cc : r) { char q[3] = { (char) (cc >> 16), (char) (cc >> 8), (char) cc }; o.write (q, 3); }
    std::printf (fails ? "d50: %d FAILED\n" : "d50: all checks passed\n", fails); return fails ? 1 : 0;
}
