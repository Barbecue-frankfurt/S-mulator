#include <cstdio>
#include <cmath>
#include <fstream>
#include <iterator>
#include <memory>
#include "Source/Screen760/S760Disk.h"
#include "Source/Engine760/S760Engine.h"
using namespace s760;
double run (DiskVolume v, int at, int vs, int rel, int velo)
{
    for (auto& q : v.patchInfo) { q.attack = at; q.vsens = vs; q.release = rel; }
    Engine e; e.prepare (44100.0); e.setSound (std::make_shared<const DiskVolume> (v)); PartCfg p[16]; p[0].patch = 0; p[0].ch = 1; e.setParts (p);
    const uint8_t m[3] = { 0x90, 60, (uint8_t) velo }; e.midi (m, 3); std::vector<float> L (4410), R (4410); double s = 0;
    float* oL[12] = {}; float* oR[12] = {};
    e.render (L.data(), R.data(), 4410, oL, oR); for (float x : L) s += x * x;
    return std::sqrt (s / 4410);
}
int main (int, char** argv)
{
    std::ifstream f (argv[1], std::ios::binary); std::vector<uint8_t> B ((std::istreambuf_iterator<char> (f)), {});
    Floppy df; parseFloppy ("L701_1.OUT", B, df); const auto& v = df.volumes[0];
    std::printf ("rms first 100 ms: base %.4f  attack+63 %.4f  vsens-63 vel40 %.4f  vel40 %.4f\n", run (v, 0, 0, 0, 100), run (v, 63, 0, 0, 100), run (v, 0, -63, 0, 40), run (v, 0, 0, 0, 40));
}
