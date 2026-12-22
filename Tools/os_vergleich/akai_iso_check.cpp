#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include "Source/Screen760/AkaiDisk.h"
using namespace s760;
int main (int argc, char** argv)
{
    std::FILE* f = std::fopen (argv[1], "rb"); std::fseek (f, 0, SEEK_END); const uint64_t sz = (uint64_t) std::ftell (f);
    auto rd = [f] (uint64_t off, size_t n, uint8_t* d) { std::fseek (f, (long) off, SEEK_SET); return std::fread (d, 1, n, f) == n; };
    AkaiDisk a; std::printf ("open %d size %llu parts %zu\n", a.open (rd, sz), (unsigned long long) sz, a.parts.size());
    int np = 0, ns = 0;
    for (size_t p = 0; p < a.parts.size(); ++p)
    {
        std::printf ("Part %c off %llu blocks %d vols %zu\n", (char) ('A' + p), (unsigned long long) a.parts[p].offset, a.parts[p].blocks, a.parts[p].vols.size());
        for (size_t v = 0; v < a.parts[p].vols.size(); ++v)
        {
            a.listFiles ((int) p, (int) v); auto& V = a.parts[p].vols[v];
            int pp = 0, ss = 0; for (auto& x : V.files) (x.type == 'p' ? pp : ss)++;
            np += pp; ns += ss;
            if (v < 3) { std::printf ("  [%s] type %d start %d: %d progs %d samples:", V.name.c_str(), V.type, V.start, pp, ss); for (size_t i = 0; i < V.files.size() && i < 6; ++i) std::printf (" %c:%s(%ld)", V.files[i].type, V.files[i].name.c_str(), V.files[i].size); std::printf ("\n"); }
        }
    }
    std::printf ("total progs %d samples %d\n", np, ns);
    // convert all programs of every volume of part A, count results
    int ok = 0, fail = 0, missing = 0; long words = 0;
    for (size_t p = 0; p < a.parts.size(); ++p)
    for (size_t v = 0; v < a.parts[p].vols.size(); ++v)
    {
        auto& V = a.parts[p].vols[v]; std::vector<int> idx; for (size_t i = 0; i < V.files.size(); ++i) if (V.files[i].type == 'p') idx.push_back ((int) i);
        DiskVolume out; std::string err; const int n = a.convertPrograms ((int) p, (int) v, idx, out, err);
        ok += n; fail += (int) idx.size() - n;
        for (auto& pa : out.partials) for (int z = 0; z < 4; ++z) if (pa.smp[z] < 0) {} 
        for (auto& s : out.samples) words += s.words;
        if ((int) p == (argc > 3 ? atoi (argv[2]) : 0) && (int) v == (argc > 3 ? atoi (argv[3]) : 0))
        {
            for (size_t i = 0; i < out.samples.size() && i < 6; ++i) { auto& s = out.samples[i]; std::printf ("   smp '%s' words %ld fc %d key %d loop %ld..%ld mode %d\n", s.name.c_str(), s.words, s.fcode, s.key, s.susS, s.susE, s.loopMode); }
            for (size_t i = 0; i < out.partials.size() && i < 6; ++i) { auto& q = out.partials[i]; std::printf ("   partial %s smp %d %d %d %d vel %d-%d tune %d pan %d %d lvl %d %d env %d %d %d %d\n", q.name.c_str(), q.smp[0], q.smp[1], q.smp[2], q.smp[3], q.velLo[0], q.velHi[0], q.tune[0], q.slotPan[0], q.slotPan[1], q.slotLevel[0], q.slotLevel[1], q.tvaT[0], q.tvaT[1], q.tvaL[2], q.tvaT[3]); }
            for (size_t i = 0; i < out.patchNames.size(); ++i) { int lo = -1, hi = -1; for (int k = 0; k < 88; ++k) if (out.patchKey[i][k] >= 0) { if (lo < 0) lo = k + 21; hi = k + 21; } std::printf ("   patch '%s' keys %d-%d\n", out.patchNames[i].c_str(), lo, hi); }
        }
    }
    std::printf ("converted %d programs, %d failed, %.1f sec audio at 44.1k\n", ok, fail, words / 44100.0);
}
