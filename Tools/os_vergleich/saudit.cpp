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
static std::vector<uint8_t> B;
static void mk (Ui& u, const char* pg) { u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.smpTarget = 0; u.setPage (pg); u.mx = u.my = -1; Screen s; u.render (s); }
static std::vector<uint32_t> px (Ui& u) { Screen s; u.render (s); std::vector<uint32_t> r ((size_t) kW * kH); s.toRgb (r.data()); return r; }
static int diff (const std::vector<uint32_t>& a, const std::vector<uint32_t>& b, int& viol) { int d = 0; viol = 0; for (size_t i = 0; i < a.size(); ++i) if (a[i] != b[i]) { ++d; if ((b[i] & 0xffffff) == 0xff00ff || ((b[i]>>16&255) > 150 && (b[i]&255) > 150 && (b[i]>>8&255) < 100)) ++viol; } return d; }
int main (int argc, char** argv)
{
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary); B.assign (std::istreambuf_iterator<char> (f), {});
    struct P { const char* n; int x, y; };
    const P pts[] = { { "TopBar", 200, 116 }, { "PlayBar", 200, 122 }, { "Wave", 200, 138 }, { "LBoxTop", 17, 138 }, { "DetBar", 200, 155 }, { "Detail", 200, 175 },
                      { "LBoxDet", 17, 175 }, { "MoveL", 37, 175 }, { "MoveR", 487, 175 }, { "[---]", 560, 116 }, { "Fast", 560, 132 }, { "X", 560, 148 }, { "Y", 560, 156 }, { "L", 560, 164 }, { "WGraph", 560, 180 } };
    for (int a = 1; a < argc; ++a)
    {
        std::printf ("== %s\n", argv[a]);
        for (const auto& p : pts)
        {
            Ui u; mk (u, argv[a]); auto base = px (u);
            u.mouseMove (p.x, p.y); auto hv = px (u); int viol; const int dh = diff (base, hv, viol);
            const std::string st = u.statusButtons();
            Ui v; mk (v, argv[a]); v.mouseMove (p.x, p.y); auto b2 = px (v); v.mouseDown (p.x, p.y, -1); auto cl = px (v); int vv; const int dl = diff (b2, cl, vv);
            const int pz = v.plZone; v.mouseUp();
            Ui w; mk (w, argv[a]); w.mouseMove (p.x, p.y); auto b3 = px (w); w.mouseDown (p.x, p.y, 1); w.mouseUp(); auto cr = px (w); int v3; const int dr = diff (b3, cr, v3);
            std::printf ("  %-8s stat=%-10s hover=%5d violett=%4d  links=%5d plZone=%2d  rechts=%5d\n", p.n, st.c_str(), dh, viol, dl, pz, dr);
        }
    }
}
