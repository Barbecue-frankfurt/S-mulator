#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <cstdio>
#include <fstream>
#define private public
#include "Source/Screen760/S760Ui.h"
#include "Source/Screen760/RolandHd.h"
#undef private
using namespace s760;
int fails = 0;
void shot (Ui& u, const std::string& n) { Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data());
  std::ofstream o ("/tmp/cd_" + n + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n"; for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); } }
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s line %d\n", #c, __LINE__); ++fails; } } while (0)
int main (int, char** argv)
{
    std::FILE* f = std::fopen (argv[1], "rb"); std::fseek (f, 0, SEEK_END); const uint64_t sz = (uint64_t) std::ftell (f);
    auto rd = [f] (uint64_t off, size_t n, uint8_t* d) { std::fseek (f, (long) off, SEEK_SET); return std::fread (d, 1, n, f) == n; };
    RolandHd h; CHECK (h.open (rd, sz));
    // performance channels: volume with "GTR:E.Ac.Chorus" (8th perf of the CD)
    int found = 0;
    for (int v = 0; v < (int) h.vols.size() && ! found; ++v)
    {
        DiskVolume dv; if (! h.loadVolume (v, dv, false)) continue;
        for (size_t i = 0; i < dv.perfNames.size(); ++i)
        {
            const auto& m = dv.perfMaps[i];
            if (dv.perfNames[i].rfind ("GTR:E.Ac.Chorus", 0) == 0)
            {
                found = 1; std::printf ("%s:", dv.perfNames[i].c_str()); for (int p = 0; p < 16; ++p) std::printf (" %d", m.chan[p]); std::printf ("\n");
                CHECK (m.chan[0] == 1 && m.chan[1] == 1 && m.chan[2] == 0 && m.chan[8] == 9 && m.chan[15] == 16);
                Ui u; u.memVol = dv; u.memLoaded = true; u.selectPerf ((int) i);
                CHECK (u.chanStr (0) == "1" && u.chanStr (2) == "--" && u.chanStr (8) == "9");
                CHECK (u.cuOff[2] && ! u.cuOff[0]);
                u.go ("PerfPlay1"); u.mouseMove (5, 5); shot (u, "perf");
                u.heldExt = [] (int ch, int n) { return ch == 0 && n == 60; };               // keyboard on channel 1 only
                { Screen s2; u.render (s2); std::vector<uint32_t> rgb ((size_t) kW * kH); s2.toRgb (rgb.data()); int dots = 0;
                  for (int r = 7; r < 15; ++r) { bool red = false; for (int x = 80; x < 96; ++x) for (int y = r * 8; y < r * 8 + 8; ++y) { const uint32_t c = rgb[(size_t) y * kW + x]; if (((c >> 16) & 255) > 180 && ((c >> 8) & 255) < 120 && (c & 255) < 120) red = true; } dots += red ? 1 : 0; }
                  std::printf ("red dots with ch1 notes: %d (parts on ch1: 2)\n", dots); CHECK (dots == 2); shot (u, "dots"); }
                CHECK (u.editPart (2, 0, 1) && ! u.cuOff[2] && u.part[2].ch == 1);        // Off -> Ch 1
                CHECK (u.editPart (2, 0, -1) && u.cuOff[2]);                               // Ch 1 -> Off
            }
            if (v == 0 && i == 0) { std::printf ("%s:", dv.perfNames[i].c_str()); for (int p = 0; p < 16; ++p) std::printf (" %d", m.chan[p]); std::printf ("\n"); CHECK (m.chan[0] == 1 && m.chan[1] == 0); }
        }
    }
    CHECK (found);
    // Select Drive "[n]" of the CD-ROM drive (six-disk changer)
    int disc = 0;
    Ui u; u.onCd = [&] { Ui::CdDev c; c.id = 4; c.disc = disc; if (disc == 0) { c.name = "L-CDP-02"; c.size = sz; c.read = rd; } return c; };
    u.onCdDisc = [&] (int n) { disc = n; };
    u.go ("DiskLoad"); u.diskCd = 4; Screen s; u.render (s);
    u.overlay = Ui::Overlay::SelectDrive; u.render (s);
    const int bx = 33 * 16 + 4, by = 13 * 8 + 4;
    CHECK (u.cdDiscAt (bx, by) == 0);
    u.mouseMove (bx, by); shot (u, "drive");
    u.mouseMove (bx, by); CHECK (u.hidesPointer()); CHECK (u.statusButtons() == "Dec/Inc");
    u.mouseDown (bx, by, 1); u.mouseUp(); CHECK (disc == 1); CHECK (u.overlay == Ui::Overlay::SelectDrive);
    u.render (s); u.mouseDown (bx, by, -1); u.mouseUp(); CHECK (disc == 0);
    u.mouseDown (bx, by, -1); u.mouseUp(); CHECK (disc == 5);
    u.wheel (bx, by, 1); CHECK (disc == 0);
    u.mouseMove (bx, 10 * 8 + 4); CHECK (u.brkAt (bx, 10 * 8 + 4) == 1 && u.statusButtons() == "Dec/Inc"); u.mouseDown (bx, 10 * 8 + 4, -1); u.mouseUp(); CHECK (u.overlay == Ui::Overlay::SelectDrive && u.diskCd == 4);
    u.mouseMove (bx, 12 * 8 + 4); shot (u, "brk"); u.mouseMove (bx, 13 * 8 + 4); shot (u, "brk2");
    // Confirmation "Clear Internal Memory Before Loading ?": no cross over Yes / No / Cancel
    Ui w; w.go ("DiskLoad"); w.ldSt = Ui::LdSt::Confirm;
    w.mouseMove (200, 122); CHECK (w.hidesPointer());
    w.mouseMove (300, 122); CHECK (w.hidesPointer()); shot (w, "conf");
    w.mouseMove (400, 122); CHECK (w.hidesPointer());
    w.mouseMove (300, 100); CHECK (! w.hidesPointer());
    w.ldSt = Ui::LdSt::Idle; w.akSt = 1; w.mouseMove (200, 122); CHECK (w.hidesPointer());
    std::printf (fails ? "chdisc: %d failures\n" : "chdisc: ok\n", fails);
}
