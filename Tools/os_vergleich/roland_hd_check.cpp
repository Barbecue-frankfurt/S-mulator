#include <cstdio>
#include <cmath>
#include "Source/Screen760/RolandHd.h"
using namespace s760;
int main (int, char** argv)
{
    std::FILE* f = std::fopen (argv[1], "rb"); std::fseek (f, 0, SEEK_END); const uint64_t sz = (uint64_t) std::ftell (f);
    auto rd = [f] (uint64_t off, size_t n, uint8_t* d) { std::fseek (f, (long) off, SEEK_SET); return std::fread (d, 1, n, f) == n; };
    RolandHd h; std::printf ("open %d\n", h.open (rd, sz));
    std::printf ("label '%s' vols %d perf %d patch %d part %d smp %d free %.1f\n", h.label.c_str(), h.nVol, h.nPerf, h.nPatch, h.nPartial, h.nSample, h.freeSec);
    for (auto& v : h.vols) std::printf ("  %s:%s  %.1fs\n", v.id.c_str(), v.name.c_str(), v.sec);
    DiskVolume d; h.loadVolume (0, d);
    std::printf ("vol0: %zu perf %zu patch %zu part %zu smp\n", d.perfNames.size(), d.patchNames.size(), d.partials.size(), d.samples.size());
    for (size_t i = 0; i < d.perfNames.size(); ++i) std::printf ("  perf %s part1 patch %d ch %d\n", d.perfNames[i].c_str(), d.perfMaps[i].patch[0], d.perfMaps[i].chan[0]);
    for (size_t i = 0; i < d.samples.size() && i < 4; ++i) { auto& s = d.samples[i]; double e = 0; for (auto x : s.pcm) e += (double) x * x; std::printf ("  smp %s words %ld blocks %d key %d rms %.0f first %d %d %d\n", s.name.c_str(), s.words, s.blocks, s.key, std::sqrt (e / std::max<size_t> (1, s.pcm.size())), s.pcm[0], s.pcm[1000], s.pcm[100000]); }
    // check: continuity of block boundaries (diff at block edges vs average)
    auto& s = d.samples[0]; double ed = 0, ad = 0; int ne = 0, na = 0; for (long i = 1; i < s.words; ++i) { const double df = std::fabs ((double) s.pcm[i] - s.pcm[i - 1]); if (i % 4608 == 0) { ed += df; ++ne; } else { ad += df; ++na; } }
    std::printf ("edge diff %.1f avg diff %.1f\n", ed / ne, ad / na);
}
