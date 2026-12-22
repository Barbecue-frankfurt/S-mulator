#include <cstdio>
#include <cmath>
#include <fstream>
#include <iterator>
#include <memory>
#include <vector>
#define private public
#include "Source/Screen760/S760Disk.h"
#include "Source/Engine760/S760Engine.h"
#undef private
using namespace s760;
int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s line %d\n", #c, __LINE__); ++fails; } } while (0)
struct Rig { Engine e; DiskVolume v; PartCfg p[16]; Globals g;
  void go () { e.prepare (44100.0); e.setSound (std::make_shared<const DiskVolume> (v)); e.setParts (p); e.setGlobals (g); }
  void midi (int a, int b, int c) { const uint8_t m[3] = { (uint8_t) a, (uint8_t) b, (uint8_t) c }; e.midi (m, 3); }
  double rms (int n = 4410) { std::vector<float> L (n), R (n); float* o[8] = {}; e.render (L.data(), R.data(), n, o, o); double s = 0; for (int i = 0; i < n; ++i) s += L[i] * L[i] + R[i] * R[i]; return std::sqrt (s / n); }
  int act () { return e.activeVoices(); } };
int main (int, char** argv)
{
    std::ifstream f (argv[1], std::ios::binary); std::vector<uint8_t> B ((std::istreambuf_iterator<char> (f)), {});
    Floppy df; parseFloppy ("L701_1.OUT", B, df); const DiskVolume base = df.volumes[0];
    auto mk = [&] { Rig r; r.v = base; r.p[0].patch = 0; r.p[0].ch = 1; return r; };
    { Rig r = mk(); for (auto& q : r.v.patchInfo) { q.bendUp = 12; q.bendDown = 12; } r.go(); r.midi (0x90, 60, 100); const double s0 = r.e.v[0].step; r.midi (0xe0, 127, 127); const double s1 = r.e.v[0].step;
      std::printf ("bend +12: ratio %.3f\n", s1 / s0); CHECK (std::fabs (s1 / s0 - 2.0) < 0.01);
      r.g.mf[1][0] = 0; r.e.setGlobals (r.g); r.midi (0xe0, 0, 64); CHECK (std::fabs (r.e.v[0].step / s1 - 1.0) < 1e-6); }               // MIDI filter: bend blocked
    { Rig r = mk(); r.g.tune = 50; r.go(); r.midi (0x90, 60, 100); const double s1 = r.e.v[0].step; Rig q = mk(); q.go(); q.midi (0x90, 60, 100);
      std::printf ("master tune +50: ratio %.4f\n", s1 / q.e.v[0].step); CHECK (std::fabs (s1 / q.e.v[0].step - std::pow (2.0, 0.5 / 12)) < 1e-4); }
    { Rig r = mk(); r.p[0].lo = 62; r.go(); r.midi (0x90, 60, 100); CHECK (r.act() == 0); r.midi (0x90, 64, 100); CHECK (r.act() > 0); }          // key range
    { Rig r = mk(); r.go(); r.midi (0x90, 60, 100); const double a = r.rms(); Rig q = mk(); q.g.level = 32; q.go(); q.midi (0x90, 60, 100); const double b = q.rms();
      std::printf ("master level 32: %.3f\n", b / a); CHECK (std::fabs (b / a - 32.0 / 127) < 0.01); }
    { Rig r = mk(); r.go(); r.midi (0x90, 60, 100); const double a = r.rms(); Rig q = mk(); for (int e = 0; e < 8; ++e) { q.g.eqHg[e] = -12; q.g.eqLg[e] = -12; q.g.eqLf[e] = 600; q.g.eqHf[e] = 750; } q.go(); q.midi (0x90, 60, 100); const double b = q.rms();
      std::printf ("EQ -12/-12: %.3f\n", b / a); CHECK (b < a * 0.8); q.g.eqOn = false; }
    { Rig r = mk(); for (auto& q : r.v.patchInfo) q.prio = 1; r.go(); for (int k = 0; k < 40; ++k) r.midi (0x90, 40 + k, 100); std::printf ("prio all on: voices %d, first note %d\n", r.act(), r.e.v[0].note); CHECK (r.e.v[0].note == 40); }
    { Rig r = mk(); r.go(); for (int k = 0; k < 40; ++k) r.midi (0x90, 40 + k, 100); bool has40 = false; for (auto& x : r.e.v) if (x.on && x.note == 40) has40 = true; CHECK (! has40); }   // last-note priority
    { Rig r = mk(); for (auto& pa : r.v.partials) pa.tvaLevelKF = 63; r.go(); r.midi (0x90, 84, 100); const double hi = r.e.v[0].baseGain; Rig q = mk(); q.go(); q.midi (0x90, 84, 100);
      std::printf ("level KF +63 at C6: %.3f\n", hi / q.e.v[0].baseGain); CHECK (hi > q.e.v[0].baseGain); }
    { Rig r = mk(); for (auto& pa : r.v.partials) { pa.tvaTimeVel = 63; pa.tvaT[0] = 60; } r.go(); r.midi (0x90, 60, 127); const float t1 = r.e.v[0].tva.tm[0]; Rig q = mk(); for (auto& pa : q.v.partials) { pa.tvaTimeVel = 0; pa.tvaT[0] = 60; } q.go(); q.midi (0x90, 60, 127);
      std::printf ("time vel +63, vel 127: T1 %.4f vs %.4f\n", t1, q.e.v[0].tva.tm[0]); CHECK (t1 < q.e.v[0].tva.tm[0]); }
    { Rig r = mk(); for (auto& pa : r.v.partials) pa.tvaRVel = 63; r.go(); r.midi (0x90, 60, 100); const float a = r.e.v[0].tva.relTime; r.midi (0x80, 60, 127);
      std::printf ("R.Velo +63 fast release: %.4f -> %.4f\n", a, r.e.v[0].tva.relTime); CHECK (r.e.v[0].tva.relTime < a); }
    { Rig r = mk(); for (auto& pa : r.v.partials) { pa.fadeL[0] = 60; pa.velLo[0] = 1; } r.go(); r.midi (0x90, 60, 20); const float a = r.e.v[0].baseGain; Rig q = mk(); q.go(); q.midi (0x90, 60, 20);
      std::printf ("SMT fade low: %.3f\n", a / q.e.v[0].baseGain); CHECK (a < q.e.v[0].baseGain); }
    { Rig r = mk(); int cr = 2, cc = 2; for (int a = 0; a < 4; ++a) if (DiskVolume::kCtlOff[2][a]) { cc = a; break; } for (auto& q : r.v.patchInfo) q.ctl[cr][cc] = 63; r.go(); r.midi (0x90, 60, 100); r.rms (64); const float a = r.e.v[0].lfoAmp; if (cc == 0) r.midi (0xe0, 127, 127); else if (cc == 1) r.midi (0xd0, 127, 0); else if (cc == 2) r.midi (0xb0, 1, 127); else r.midi (0xb0, 7, 127); r.rms (64);
      std::printf ("ctl matrix TVA/Mod: amp %.2f -> %.2f (col %d)\n", a, r.e.v[0].lfoAmp, cc); if (DiskVolume::kCtlOff[2][cc]) CHECK (r.e.v[0].lfoAmp > a); }
    { Rig r = mk(); r.g.mf[8][0] = 7; r.go(); r.midi (0x90, 60, 10); Rig q = mk(); q.go(); q.midi (0x90, 60, 127); CHECK (std::fabs (r.e.v[0].baseGain - q.e.v[0].baseGain) < 1e-6); }  // vel curve 7 = fixed
    std::printf (fails ? "engfx: %d failures\n" : "engfx: ok\n", fails);
}
