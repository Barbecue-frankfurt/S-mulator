// Disk Save to the hard disk (18.12.): L701_1/2 saved as a volume onto the empty HD10 must give byte for byte the image of the real S-760.
#include "Source/Screen760/RolandHd.h"
#include "Source/Screen760/S760Disk.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <cstring>
using namespace s760;
static std::vector<uint8_t> rd (const char* p) { std::ifstream f (p, std::ios::binary); return std::vector<uint8_t> ((std::istreambuf_iterator<char> (f)), {}); }
int main (int argc, char** argv)
{
    if (argc < 5) { std::printf ("usage: hdsave L701_1 L701_2 hd_copy(will be written) [mode]\n"); return 2; }
    Floppy fl; if (! parseFloppy ("L701_1.OUT", rd (argv[1]), fl)) { std::printf ("floppy: %s\n", fl.error.c_str()); return 1; }
    DiskVolume v = fl.volumes[0]; mergeDisk (v, rd (argv[2]));
    // keep the memory format round trip in the test (the plugin keeps the memory this way)
    DiskVolume v2; if (! loadMemory (saveMemory (v), v2)) { std::printf ("memory round trip failed\n"); return 1; } v = v2;
    FILE* f = std::fopen (argv[3], "r+b"); if (! f) return 1;
    auto rdr = [f] (uint64_t o, size_t n, uint8_t* d) { std::fseek (f, (long) o, SEEK_SET); return std::fread (d, 1, n, f) == n; };
    auto wr = [f] (uint64_t o, const uint8_t* d, size_t n) { std::fseek (f, (long) o, SEEK_SET); return std::fwrite (d, 1, n, f) == n; };
    std::fseek (f, 0, SEEK_END); const uint64_t size = (uint64_t) std::ftell (f);
    RolandHd hd; if (! hd.open (rdr, size)) { std::printf ("open failed\n"); return 1; }
    RolandHd::SaveReq rq; rq.target = std::atoi (argv[4]); RolandHd::SaveResult res;
    if (argc > 5) { rq.id = argv[5]; }
    if (rq.target == 2) rq.items = { 0 };
    hd.save (v, rq, wr, res); std::printf ("same names: %d %d %d %d %d\n", res.same[0], res.same[1], res.same[2], res.same[3], res.same[4]);
    rq.sameName = argc > 6 ? std::atoi (argv[6]) : 0;
    if (! hd.save (v, rq, wr, res)) { std::printf ("save: %s\n", res.error.c_str()); return 1; }
    std::fflush (f);
    std::printf ("written: %d %d %d %d %d  free %d\n", res.written[0], res.written[1], res.written[2], res.written[3], res.written[4], res.freeBlocks);
    RolandHd h2; if (! h2.open (rdr, size)) { std::printf ("reopen failed\n"); return 1; }
    std::printf ("after: vols %d perfs %d patches %d partials %d samples %d free %.1f sec\n", h2.nVol, h2.nPerf, h2.nPatch, h2.nPartial, h2.nSample, h2.freeSec);
    DiskVolume back; if (h2.nVol > 0 && h2.loadVolume (0, back)) std::printf ("volume 1: %s:%s perfs %zu patches %zu partials %zu samples %zu\n", back.id.c_str(), back.name.c_str(), back.perfNames.size(), back.patchNames.size(), back.partials.size(), back.samples.size());
    std::fclose (f);
    return 0;
}
