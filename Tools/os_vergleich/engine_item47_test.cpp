#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <fstream>
#include <iterator>
#include <cstdio>
#define private public
#include "Source/Screen760/S760Ui.h"
#include "Source/Engine760/S760Engine.h"
#undef private
using namespace s760;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL line %d: %s\n", __LINE__, #c); ++bad; } } while (0)
// item 47: OneShot samples release on note-off, patch 1Shot Mode, Time KF / Time-Vel from the OS code
int main (int, char** argv) { std::ifstream f (argv[1], std::ios::binary); std::vector<uint8_t> B ((std::istreambuf_iterator<char> (f)), {});
 int bad = 0;
 Ui u; u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true;
 auto run = [&] (int loopMode, int patchOneShot, int tkf, int tvel, int vel, int keyOff, double& t1) {
     auto v = std::make_shared<DiskVolume> (u.mem());
     for (auto& p : v->partials) { p.tvaT[3] = 40; p.tvaRVel = 0; p.tvaL[0] = 0; for (int k = 0; k < 3; ++k) p.tvaL[k + 1] = 127; p.tvaT[0] = 60; p.tvaT[1] = p.tvaT[2] = 0; p.tvaKeyF = tkf; p.tvaKfPt = 60; p.tvaTimeVel = tvel; }
     for (auto& s : v->samples) { s.loopMode = loopMode; }
     for (auto& pi : v->patchInfo) { pi.release = 0; pi.oneShot = patchOneShot; pi.octave = 0; }
     Engine e; e.prepare (44100); e.setSound (v); PartCfg c[16]; c[0].patch = 0; c[0].omni = true; c[0].out = -1; e.setParts (c);
     int note = 60 + keyOff;
     uint8_t on[3] = { 0x90, (uint8_t) note, (uint8_t) vel }, of[3] = { 0x80, (uint8_t) note, 64 }; e.midi (on, 3);
     std::vector<float> L (441), R (441); int mode = -1;
     for (auto& x : e.v) if (x.on) mode = x.mode;
     t1 = 0; for (auto& x : e.v) if (x.on) { t1 = x.tva.tm[0]; break; }
     for (int b = 0; b < 5; ++b) e.render (L.data(), R.data(), 441, nullptr, nullptr);
     e.midi (of, 3); int n = 0; for (; n < 3000 && e.activeVoices() > 0; ++n) e.render (L.data(), R.data(), 441, nullptr, nullptr);
     return std::make_pair (n * 0.01, mode); };
 double t1, t0;
 // a long OneShot sample: before, the voice ran to the end of the data; now the release (Time 40 = 0.78 s) ends it
 auto a = run (2, 0, 0, 0, 100, 0, t1); CHECK (a.first < 1.2); CHECK (a.second == 2);
 auto b = run (0, 1, 0, 0, 100, 0, t1); CHECK (b.second == 2);            // patch 1Shot Mode: Forward -> OneShot
 auto c = run (6, 1, 0, 0, 100, 0, t1); CHECK (c.second == 5);            // Rev -> RevOne
 auto d = run (0, 0, 0, 0, 100, 0, t1); CHECK (d.second == 0);
 // Time KF 63, one octave up: (60-72)*63/32 = -23 -> 2^(-23/12)
 run (0, 0, 0, 0, 100, 0, t0); run (0, 0, 63, 0, 100, 12, t1); CHECK (t1 / t0 > 0.262 && t1 / t0 < 0.267);
 run (0, 0, 63, 0, 100, -24, t1); CHECK (t1 / t0 > 1.62 && t1 / t0 < 1.63);      // capped at 1.625
 // Time-Vel 63: velocity 127 -> i = 64 - 63*63/64 = 2 -> 2/64; velocity 1 -> 126/64
 run (0, 0, 0, 63, 127, 0, t1); CHECK (t1 / t0 > 0.031 && t1 / t0 < 0.032);
 run (0, 0, 0, 63, 1, 0, t1); CHECK (t1 / t0 > 1.96 && t1 / t0 < 1.97);
 std::printf (bad ? "eng47: %d failures\n" : "eng47: ok\n", bad); return bad; }
