#include <fstream>
#include <iterator>
#include <cstdio>
#include <cmath>
#define private public
#include "Source/Engine760/S760Engine.h"
#include "Source/Screen760/S760Disk.h"
#undef private
using namespace s760;
static std::vector<uint8_t> rd (const std::string& p) { std::ifstream f (p, std::ios::binary); return std::vector<uint8_t> ((std::istreambuf_iterator<char> (f)), std::istreambuf_iterator<char>()); }
int main (int, char** argv) {
  std::string D = argv[1];
  Floppy a; parseFloppy ("L701_1.OUT", rd (D + "/L701_1.OUT"), a); Floppy b; parseFloppy ("L701_2.OUT", rd (D + "/L701_2.OUT"), b);
  mergeDisk (a.volumes[0], rd (D + "/L701_2.OUT"));
  DiskVolume v = a.volumes[0];
  int pat = -1, key = -1; for (int p = 0; p < (int) v.patchKey.size() && pat < 0; ++p) for (int k = 0; k < 88; ++k) if (v.patchKey[p][k] == 14) { pat = p; key = k + 21; }
  std::printf ("partial 15 in patch %d key %d, sample complete %d mode %d\n", pat + 1, key, v.samples[20].complete, v.samples[20].loopMode);
  Engine e; e.prepare (44100); e.setSound (std::make_shared<const DiskVolume> (v)); PartCfg p[16]; p[0].patch = pat; p[0].ch = 1; e.setParts (p); Globals g; e.setGlobals (g);
  const uint8_t on[3] = { 0x90, (uint8_t) key, 100 }, off[3] = { 0x80, (uint8_t) key, 0 };
  e.midi (on, 3); std::vector<float> L (441), R (441); float* o[8] = {};
  for (int i = 0; i < 100; ++i) e.render (L.data(), R.data(), 441, o, o);   // 1 s
  for (auto& x : e.v) if (x.on) std::printf ("voice mode %d lpOk %d pos %.0f l0 %.0f l1 %.0f N %zu dir %d rel tva %.3f\n", x.mode, (int) x.lpOk, x.pos, x.l0, x.l1, x.s->pcm.size(), x.dir, x.tva.relTime);
  e.midi (off, 3); int ms = 0; double last = 0;
  for (int i = 0; i < 1000 && e.activeVoices() > 0; ++i) { e.render (L.data(), R.data(), 441, o, o); double s = 0; for (float x : L) s += x * x; last = std::sqrt (s / 441); ms += 10; if (i % 20 == 0) std::printf ("  +%d ms rms %.4f voices %d pos %.0f dir %d rel %d\n", ms, last, e.activeVoices(), e.v[0].pos, e.v[0].dir, (int) e.v[0].released); }
  std::printf ("release lasted %d ms\n", ms);
}
