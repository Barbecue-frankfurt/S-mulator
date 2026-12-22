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
void shot (Ui& u, const std::string& n) { Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data());
  std::ofstream o ("/tmp/iso_" + n + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n"; for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); } }
int main (int, char** argv)
{
    std::FILE* f = std::fopen (argv[1], "rb"); std::fseek (f, 0, SEEK_END); const uint64_t sz = (uint64_t) std::ftell (f);
    auto rd = [f] (uint64_t off, size_t n, uint8_t* d) { std::fseek (f, (long) off, SEEK_SET); return std::fread (d, 1, n, f) == n; };
    Ui u; u.onCd = [&] { Ui::CdDev c; c.id = 4; c.name = "Kid.Nepro_AKA"; c.size = sz; c.read = rd; return c; };
    u.go ("DiskConvert"); u.diskCd = 4;
    std::printf ("akaiOn %d\n", u.akaiOn());
    u.mouseMove (4 * 16, 6 * 8 + 4); u.mouseDown (4 * 16, 6 * 8 + 4, 1); u.mouseUp();   // Part B
    u.mouseMove (14 * 16, 6 * 8 + 4); u.mouseDown (14 * 16, 6 * 8 + 4, 1); u.mouseUp();  // Volm 2
    u.mouseMove (100, 10 * 8 + 4); shot (u, "B2");
    u.mouseDown (14 * 16, 6 * 8 + 4, -1); u.mouseUp();                                     // back to Volume 1
    u.mouseDown (100, 8 * 8 + 4, -1); u.mouseUp(); u.mouseDown (300, 195, -1); u.mouseUp(); // mark CLAVINOVA, ConvLD
    u.mouseDown (200, 122, -1); u.mouseUp();                                               // Yes: clear
    for (int i = 0; i < 400; ++i) u.tick (20); shot (u, "B1_working");
    for (int i = 0; i < 20000 && u.akSt != 0; ++i) u.tick (20); shot (u, "B1_done");
    const auto& m = u.mem(); long peak = 0; for (auto& s : m.samples) for (auto x : s.pcm) peak = std::max<long> (peak, std::abs ((int) x));
    std::printf ("memory: %zu patches %zu partials %zu samples, used %.1f sec, peak %ld, free %.1f\n", m.patchKey.size(), m.partials.size(), m.samples.size(), m.usedSec, peak, u.ldIntSec);
    u.go ("PatchSplit"); u.mx = u.my = -1; shot (u, "patchsplit");
    u.go ("PartialTVA"); shot (u, "tva");
}
