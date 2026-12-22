// dumps every emulator page as text: per cell the recognised character (ROM glyph) and its colour
#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <fstream>
#include <iterator>
#include <cstdio>
#include <map>
#define private public
#include "Source/Screen760/S760Ui.h"
#undef private
using namespace s760;
static const char* colName (int c) { static const char* n[] = { "K", "B", "G", "C", "R", "M", "Y", "W" }; return c >= 0 && c < 8 ? n[c] : "?"; }
int main (int argc, char** argv)
{
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary);
    std::vector<uint8_t> b ((std::istreambuf_iterator<char> (f)), {});
    uint8_t g[256][8]; for (int ch = 0; ch < 256; ++ch) Screen::glyphRows ((char) ch, g[ch]);
    std::FILE* out = std::fopen (argv[1], "w");
    for (const auto& pd : Ui::pages())
        for (int st = 0; st < 2; ++st)
        {
            Ui u;
            if (st) { u.setFloppy ("L701_1.OUT", b); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.smpTarget = 0; }
            u.setPage (pd.id); u.mouseMove (639, 199); u.mx = u.my = -1;
            Screen s; u.render (s);
            std::fprintf (out, "PAGE %s %d\n", pd.id, st);
            for (int r = 0; r < 25; ++r)
            {
                std::string txt, col;
                for (int c = 0; c < 40; ++c)
                {
                    // colours present in the cell
                    int cnt[16] = {}; for (int y = 0; y < 8; ++y) for (int x = 0; x < 16; ++x) cnt[s.at (c * 16 + x, r * 8 + y) & 15]++;
                    int best = -1, bestCol = -1, bestErr = 1 << 30;
                    for (int fg = 0; fg < 8; ++fg)
                    {
                        if (! cnt[fg]) continue;
                        uint8_t m[8]; for (int y = 0; y < 8; ++y) { m[y] = 0; for (int x = 0; x < 8; ++x) if ((s.at (c * 16 + 2 * x, r * 8 + y) & 15) == fg) m[y] |= (uint8_t) (0x80 >> x); }
                        for (int ch = 0x21; ch < 256; ++ch)
                        {
                            int e = 0; bool any = false; for (int y = 0; y < 8; ++y) { e += __builtin_popcount (m[y] ^ g[ch][y]); any |= g[ch][y] != 0; }
                            if (any && e < bestErr) { bestErr = e; best = ch; bestCol = fg; }
                        }
                    }
                    if (best >= 0 && bestErr == 0) { txt += (char) best; col += colName (bestCol); }
                    else { txt += ' '; col += '.'; }
                }
                std::fprintf (out, "%02d|", r); std::fwrite (txt.data(), 1, txt.size(), out); std::fprintf (out, "|%s\n", col.c_str());
            }
        }
    std::fclose (out);
}
