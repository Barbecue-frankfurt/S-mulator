// Create HD Image 760 (item 58 f): RolandHd::blankHead against the empty 650 MB device image (outside the OS areas byte-exact), then 40..600 MB open. Usage: hd_blank_test "HD00_512 Roland S760.img"
#include "Source/Screen760/RolandHd.h"
#include <cstdio>
#include <vector>
using namespace s760;
int main (int, char** argv) {
  FILE* f = std::fopen (argv[1], "rb"); std::vector<uint8_t> t (0x3B6000); std::fread (t.data(), 1, t.size(), f);
  auto b = RolandHd::blankHead (681574400, "Mendonca 00");
  int diff = 0, os = 0;
  for (size_t i = 0; i < b.size(); ++i) if (b[i] != t[i]) { if ((i >= 0x400 && i < 0x80800) || (i >= 0x2B5800 && i < 0x335C00)) ++os; else { if (diff < 5) std::printf ("diff %zx %02x %02x\n", i, b[i], t[i]); ++diff; } }
  std::printf ("diff outside OS %d, OS bytes not copied %d\n", diff, os);
  for (int mb : { 40, 100, 250, 500, 600 }) {
    auto h = RolandHd::blankHead ((uint64_t) mb << 20, "NEW");
    std::vector<uint8_t> img = h; img.resize ((size_t) mb << 20, 0);
    RolandHd r; const bool ok = r.open ([&] (uint64_t o, size_t n, uint8_t* p) { if (o + n > img.size()) return false; std::copy (img.begin() + (long) o, img.begin() + (long) (o + n), p); return true; }, img.size());
    std::printf ("%d MB open %d free %.1f s vols %zu label [%s]\n", mb, ok, r.freeSec, r.vols.size(), r.label.c_str()); }
}
