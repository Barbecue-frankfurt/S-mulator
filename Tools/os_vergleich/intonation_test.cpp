#include <cstdio>
#include <cmath>
#include <vector>
#include <memory>
#include "Source/Screen760/RolandHd.h"
#include "Source/Engine760/S760Engine.h"
using namespace s760;
static double f0 (const std::vector<float>& v, double rate)
{
    const long n = (long) v.size(); std::vector<double> r (3001, 0); double bv = -1;
    for (int lag = 20; lag <= 3000 && lag < n / 2; ++lag) { double c = 0, e = 0, e2 = 0; for (long i = 0; i + lag < n; i += 2) { c += v[i] * v[i + lag]; e += v[i] * v[i]; e2 += v[i + lag] * v[i + lag]; } r[lag] = c / std::sqrt (e * e2 + 1e-12); bv = std::max (bv, r[lag]); }
    int best = 0; for (int lag = 21; lag < 3000; ++lag) if (r[lag] > 0.9 * bv && r[lag] >= r[lag - 1] && r[lag] >= r[lag + 1]) { best = lag; break; }
    double l = best; { const double a = r[best - 1], b = r[best], c = r[best + 1]; l += 0.5 * (a - c) / (a - 2 * b + c); }
    return rate / l;
}
int main (int argc, char** argv)
{
    std::FILE* f = std::fopen (argv[1], "rb"); std::fseek (f, 0, SEEK_END); const uint64_t sz = (uint64_t) std::ftell (f);
    auto rd = [f] (uint64_t off, size_t n, uint8_t* d) { std::fseek (f, (long) off, SEEK_SET); return std::fread (d, 1, n, f) == n; };
    RolandHd h; h.open (rd, sz);
    const int vi = atoi (argv[2]);
    auto d = std::make_shared<DiskVolume>(); h.loadVolume (vi, *d);
    Engine e; e.prepare (48000); e.setSound (d);
    PartCfg pc[16]; pc[0].patch = argc > 3 ? atoi (argv[3]) : 0; pc[0].ch = 1; e.setParts (pc);
    std::printf ("volume %s, patch %s\n", d->name.c_str(), d->patchNames[(size_t) pc[0].patch].c_str());
    for (int note = argc > 4 ? atoi (argv[4]) : 55; note < (argc > 4 ? atoi (argv[4]) : 55) + 14; ++note)
    {
        const uint8_t on[3] = { 0x90, (uint8_t) note, 100 }; e.midi (on, 3);
        std::vector<float> L (4800), R (4800), all; float* oL[8] = {}; float* oR[8] = {};
        for (int b = 0; b < 6; ++b) { e.render (L.data(), R.data(), 4800, oL, oR); if (b >= 3) for (int i = 0; i < 4800; ++i) all.push_back (L[i] + R[i]); }
        const uint8_t of[3] = { 0x80, (uint8_t) note, 0 }; e.midi (of, 3);
        for (int b = 0; b < 10; ++b) e.render (L.data(), R.data(), 4800, oL, oR);
        const double fq = f0 (all, 48000), m = 69 + 12 * std::log2 (fq / 440.0);
        const int part = d->patchKey[(size_t) pc[0].patch][(size_t) (note - 21)];
        const int sm = part >= 0 ? d->partials[(size_t) part].smp[0] : -1;
        std::printf ("note %d -> %.2f (dev %+.0f cents mod 12) sample %s key %d tune %d\n", note, m, std::remainder ((m - note) * 100, 1200), sm >= 0 ? d->samples[(size_t) sm].name.c_str() : "-", sm >= 0 ? d->samples[(size_t) sm].key : -1, part >= 0 ? d->partials[(size_t) part].tune[0] : 0);
    }
}
