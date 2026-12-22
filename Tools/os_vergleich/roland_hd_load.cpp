#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <cmath>
#include <cstdio>
#define private public
#include "Source/Screen760/S760Ui.h"
#include "Source/Engine760/S760Engine.h"
#undef private
using namespace s760;
void shot (Ui& u, const char* n) { Screen sc; u.render (sc); std::vector<uint32_t> rgb ((size_t) kW * kH); sc.toRgb (rgb.data()); char fn[64]; std::snprintf (fn, sizeof fn, "/tmp/rh_%s.ppm", n); FILE* o = std::fopen (fn, "wb"); std::fprintf (o, "P6\n640 200\n255\n"); for (uint32_t c : rgb) { unsigned char q[3] = { (unsigned char) (c >> 16), (unsigned char) (c >> 8), (unsigned char) c }; std::fwrite (q, 1, 3, o); } std::fclose (o); }
int main (int, char** argv)
{
    std::FILE* f = std::fopen (argv[1], "rb"); std::fseek (f, 0, SEEK_END); const uint64_t sz = (uint64_t) std::ftell (f);
    auto rd = [f] (uint64_t off, size_t n, uint8_t* d) { std::fseek (f, (long) off, SEEK_SET); return std::fread (d, 1, n, f) == n; };
    Ui u; std::shared_ptr<const DiskVolume> snd; u.onSound = [&] (std::shared_ptr<const DiskVolume> v) { snd = v; };
    u.onCd = [&] { Ui::CdDev c; c.id = 4; c.name = "L-CDP-02"; c.size = sz; c.read = rd; return c; };
    u.go ("DiskLoad"); u.diskCd = 4; u.mouseMove (100, 9 * 8 + 4); shot (u, "list");
    for (int i = 0; i < 8; ++i) u.wheel (100, 12 * 8 + 4, -1); shot (u, "scrolled");
    u.diskTop = 0; u.mouseDown (100, 8 * 8 + 4, -1); u.mouseUp();                 // mark volume 1 (Steel String)
    u.mouseDown (300, 195, -1); u.mouseUp(); std::printf ("ldSt %d ldHd %d\n", (int) u.ldSt, u.ldHd);
    u.mouseDown (200, 122, -1); u.mouseUp();                                       // Yes
    for (int i = 0; i < 300; ++i) u.tick (20); shot (u, "working");
    for (int i = 0; i < 100000 && u.ldSt != Ui::LdSt::Idle; ++i) u.tick (20);
    const auto& m = u.mem(); std::printf ("memory %s:%s perf %zu patch %zu part %zu smp %zu used %.1f int %.1f\n", m.id.c_str(), m.name.c_str(), m.perfNames.size(), m.patchNames.size(), m.partials.size(), m.samples.size(), m.usedSec, u.ldIntSec);
    u.go ("PerfPlay1"); u.mx = u.my = -1; shot (u, "perf");
    Engine e; e.prepare (44100); e.setSound (snd);
    PartCfg pc[16]; for (int p = 0; p < 16; ++p) { pc[p].patch = u.part[p].patch; pc[p].ch = u.part[p].ch; pc[p].lev = u.part[p].lev; } e.setParts (pc);
    for (int note : { 52, 60, 67 })
    {
        const uint8_t on[3] = { 0x90, (uint8_t) note, 100 }; e.midi (on, 3);
        std::vector<float> L (4410), R (4410); float* oL[8] = {}; float* oR[8] = {}; double sum = 0;
        for (int b = 0; b < 10; ++b) { e.render (L.data(), R.data(), 4410, oL, oR); for (int i = 0; i < 4410; ++i) sum += L[i] * L[i] + R[i] * R[i]; }
        const uint8_t of[3] = { 0x80, (uint8_t) note, 0 }; e.midi (of, 3); std::printf ("note %d rms %.4f\n", note, std::sqrt (sum / 88200));
    }
}
