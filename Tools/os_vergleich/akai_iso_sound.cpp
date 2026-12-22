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
int main (int, char** argv)
{
    std::FILE* f = std::fopen (argv[1], "rb"); std::fseek (f, 0, SEEK_END); const uint64_t sz = (uint64_t) std::ftell (f);
    auto rd = [f] (uint64_t off, size_t n, uint8_t* d) { std::fseek (f, (long) off, SEEK_SET); return std::fread (d, 1, n, f) == n; };
    Ui u; std::shared_ptr<const DiskVolume> snd; u.onSound = [&] (std::shared_ptr<const DiskVolume> v) { snd = v; };
    u.onCd = [&] { Ui::CdDev c; c.id = 4; c.name = "Kid"; c.size = sz; c.read = rd; return c; };
    u.go ("DiskConvert"); u.diskCd = 4;
    u.mouseMove (14 * 16, 6 * 8 + 4); u.mouseDown (14 * 16, 6 * 8 + 4, 1); u.mouseUp(); u.mouseDown (14 * 16, 6 * 8 + 4, 1); u.mouseUp();   // Volume 003 (TR808 KIT ...)
    const auto pr = u.akaiProgs(); std::printf ("vol %d progs %zu\n", u.akVol, pr.size());
    for (int i = 0; i < 16 && i < (int) pr.size(); ++i) std::printf ("  %d %s\n", i, u.akai.parts[0].vols[(size_t) u.akVol].files[(size_t) pr[(size_t) i]].name.c_str());
    // mark "808 KIT" (index 5) and convert with Yes
    u.mouseDown (100, (8 + 5) * 8 + 4, -1); u.mouseUp(); u.mouseDown (300, 195, -1); u.mouseUp(); u.mouseDown (200, 122, -1); u.mouseUp();
    for (int i = 0; i < 50000 && u.akSt != 0; ++i) u.tick (20);
    std::printf ("playCount %d parts: p1 patch %d ch %d; patches %zu\n", u.playCount(), u.part[0].patch, u.part[0].ch, u.mem().patchKey.size());
    u.go ("PerfPlay1"); u.mx = u.my = -1;
    { Screen sc; u.render (sc); std::vector<uint32_t> rgb ((size_t) kW * kH); sc.toRgb (rgb.data()); FILE* o = std::fopen ("/tmp/perf.ppm", "wb"); std::fprintf (o, "P6\n640 200\n255\n"); for (uint32_t c : rgb) { unsigned char q[3] = { (unsigned char) (c >> 16), (unsigned char) (c >> 8), (unsigned char) c }; std::fwrite (q, 1, 3, o); } std::fclose (o); }
    Engine e; e.prepare (44100); e.setSound (snd);
    PartCfg pc[16]; for (int p = 0; p < 16; ++p) { pc[p].patch = u.part[p].patch; pc[p].ch = u.part[p].ch; pc[p].lev = u.part[p].lev; }
    e.setParts (pc);
    for (int note : { 36, 38, 42, 46, 49 })
    {
        const uint8_t on[3] = { 0x90, (uint8_t) note, 100 }; e.midi (on, 3);
        std::vector<float> L (4410), R (4410); float* oL[8] = {}; float* oR[8] = {};
        double sum = 0; for (int b = 0; b < 10; ++b) { e.render (L.data(), R.data(), 4410, oL, oR); for (int i = 0; i < 4410; ++i) sum += L[i] * L[i] + R[i] * R[i]; }
        const uint8_t of[3] = { 0x80, (uint8_t) note, 0 }; e.midi (of, 3);
        std::printf ("note %d rms %.4f\n", note, std::sqrt (sum / 88200));
    }
}
