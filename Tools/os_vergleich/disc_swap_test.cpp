#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <cstdio>
#define private public
#include "Source/Screen760/S760Ui.h"
#undef private
using namespace s760;
int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s line %d\n", #c, __LINE__); ++fails; } } while (0)
int main (int, char** argv)
{
    std::FILE* f = std::fopen (argv[1], "rb"); std::fseek (f, 0, SEEK_END); const uint64_t sz = (uint64_t) std::ftell (f);
    auto rd = [f] (uint64_t off, size_t n, uint8_t* d) { std::fseek (f, (long) off, SEEK_SET); return std::fread (d, 1, n, f) == n; };
    std::FILE* g = std::fopen (argv[2], "rb"); std::fseek (g, 0, SEEK_END); const uint64_t sz2 = (uint64_t) std::ftell (g);
    auto rd2 = [g] (uint64_t off, size_t n, uint8_t* d) { std::fseek (g, (long) off, SEEK_SET); return std::fread (d, 1, n, g) == n; };
    int disc = 1;
    Ui u; u.onCd = [&] { Ui::CdDev c; if (disc == 1) { c.id = 4; c.name = "L-CDP-02"; c.size = sz; c.read = rd; } else if (disc == 2) { c.id = 4; c.name = "Kid"; c.size = sz2; c.read = rd2; } return c; };
    u.go ("DiskLoad"); u.diskCd = 4; Screen s; u.render (s);
    u.mouseDown (100, 8 * 8 + 4, -1); u.mouseUp(); u.mouseDown (100, 10 * 8 + 4, -1); u.mouseUp(); CHECK (u.diskMarks != 0);
    disc = 0; u.render (s); CHECK (u.diskMarks == 0);                                 // ejected
    disc = 1; u.render (s); u.mouseDown (100, 8 * 8 + 4, -1); u.mouseUp(); CHECK (u.diskMarks != 0);
    disc = 2; u.render (s); CHECK (u.diskMarks == 0);                                 // other disc (Akai)
    u.go ("DiskConvert"); u.render (s); u.mouseDown (100, 8 * 8 + 4, -1); u.mouseUp(); CHECK (! u.akMarks.empty());
    disc = 0; u.render (s); disc = 2; u.render (s); CHECK (u.akMarks.empty());       // Akai disc out and in again
    u.mouseDown (100, 8 * 8 + 4, -1); u.mouseUp(); CHECK (! u.akMarks.empty());
    disc = 1; u.render (s); disc = 2; u.render (s); CHECK (u.akMarks.empty());       // swapped for another disc and back
    std::printf (fails ? "swap: %d failures\n" : "swap: ok\n", fails);
}
