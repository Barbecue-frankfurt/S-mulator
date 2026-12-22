#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <fstream>
#include <iterator>
#include <cstdio>
#include <map>
#include <cstring>
#define private public
#include "Source/Screen760/S760Ui.h"
#undef private
using namespace s760;
static uint8_t G[256][8];
static std::vector<uint32_t> rgbOf (Ui& u) { Screen s; u.render (s); std::vector<uint32_t> r ((size_t) kW * kH); s.toRgb (r.data()); return r; }
// read the glyph in a cell: foreground = colour that is not the cell's majority background
static int cellChar (const std::vector<uint32_t>& p, int row, int col, uint32_t& fg)
{
    std::map<uint32_t,int> cnt; for (int y = 0; y < 8; ++y) for (int x = 0; x < 16; ++x) cnt[p[(size_t) (row * 8 + y) * kW + col * 16 + x]]++;
    uint32_t bg = 0; int m = -1; for (auto& [c, n] : cnt) if (n > m) { m = n; bg = c; }
    fg = 0; for (auto& [c, n] : cnt) if (c != bg) fg = c;
    uint8_t g[8]; for (int y = 0; y < 8; ++y) { g[y] = 0; for (int k = 0; k < 8; ++k) if (p[(size_t) (row * 8 + y) * kW + col * 16 + 2 * k] != bg) g[y] |= 1 << (7 - k); }
    for (int ch = 1; ch < 256; ++ch) if (! std::memcmp (g, G[ch], 8)) return ch;
    return -1;
}
static std::string rowText (const std::vector<uint32_t>& p, int row, int c0)
{
    std::string t; for (int c = c0; c < 40 && c < c0 + 22; ++c) { uint32_t fg; int ch = cellChar (p, row, c, fg); t += ch >= 32 && ch < 127 ? (char) ch : ch == 0 ? ' ' : '.'; } return t;
}
int main()
{
    for (int ch = 0; ch < 256; ++ch) Screen::glyphRows ((char) ch, G[ch]);
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary);
    std::vector<uint8_t> b ((std::istreambuf_iterator<char> (f)), {});
    for (const auto& pd : Ui::pages())
        for (int st = 1; st < 2; ++st)
        {
            auto mk = [&] (Ui& u) { u.setFloppy ("L701_1.OUT", b); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.smpTarget = 0;
                for (int p = 0; p < 16; ++p) u.part[p].patch = u.memVol.perfMaps.empty() ? -1 : u.memVol.perfMaps[0].patch[p];
                u.setPage (pd.id); u.mx = u.my = -1; };
            Ui u; mk (u);
            auto px = rgbOf (u);
            for (int r = 3; r < 24; ++r)
                for (int c = 0; c < 40; ++c)
                {
                    uint32_t fg; if (cellChar (px, r, c, fg) != 4) continue;
                    Ui v; mk (v); v.mouseMove (c * 16 + 6, r * 8 + 4);
                    const std::string stat = v.statusButtons();
                    auto hp = rgbOf (v); int diff = 0; for (int y = r * 8 - 2; y < r * 8 + 10; ++y) for (int x = std::max (0, c * 16 - 4); x < c * 16 + 20; ++x) if (y >= 0 && y < kH) diff += hp[(size_t) y * kW + x] != px[(size_t) y * kW + x];
                    v.mouseDown (c * 16 + 6, r * 8 + 4, -1); v.mouseUp();
                    std::string res = v.selSample ? "SelectSample" : v.selPatch ? (v.patPart == -2 ? "SelectPerform" : "SelectPatch") : v.overlay != Ui::Overlay::None ? "Overlay" + std::to_string ((int) v.overlay) : v.pageId != u.pageId ? "Page:" + v.pageId : "-";
                    Ui w; mk (w); w.mouseDown (c * 16 + 6, r * 8 + 4, 1); w.mouseUp();
                    std::string rr = w.ascii ? "ASCII" : w.selSample ? "SelectSample" : w.selPatch ? "SelectPatch" : w.overlay != Ui::Overlay::None ? "Overlay" : w.pageId != u.pageId ? "Page" : "-";
                    std::printf ("%-14s r%2d c%2d hover=%3d stat=%-10s links=%-13s rechts=%-12s | %s\n", pd.id, r, c, diff, stat.c_str(), res.c_str(), rr.c_str(), rowText (px, r, c + 1).c_str());
                }
        }
}
