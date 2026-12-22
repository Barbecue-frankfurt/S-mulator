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
// envelope times from the OS table 0xB6B78 at 20 ms per step; release curved (quadratic); Forward loop goes on after the note-off
int main (int, char** argv) { std::ifstream f (argv[1], std::ios::binary); std::vector<uint8_t> B ((std::istreambuf_iterator<char> (f)), {});
 int bad = 0;
 Ui u; u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true;
 auto tail = [&] (int t4, int relOff) {
     auto v = std::make_shared<DiskVolume> (u.mem());
     for (auto& p : v->partials) { p.tvaT[3] = t4; p.tvaRVel = 0; p.tvaL[0] = 0; for (int k = 0; k < 3; ++k) p.tvaL[k + 1] = 127; p.tvaT[0] = p.tvaT[1] = p.tvaT[2] = 0; }
     for (auto& s : v->samples) s.loopMode = 0;
     for (auto& pi : v->patchInfo) pi.release = relOff;
     Engine e; e.prepare (44100); e.setSound (v); PartCfg c[16]; c[0].patch = 0; c[0].omni = true; c[0].out = -1; e.setParts (c);
     int note = -1; for (int k = 0; k < 88 && note < 0; ++k) if (v->patchKey[0][(size_t) k] >= 0) note = 21 + k;
     uint8_t on[3] = { 0x90, (uint8_t) note, 100 }, of[3] = { 0x80, (uint8_t) note, 64 }; e.midi (on, 3);
     std::vector<float> L (441), R (441); for (int b = 0; b < 20; ++b) e.render (L.data(), R.data(), 441, nullptr, nullptr);
     e.midi (of, 3); int n = 0; for (; n < 3000 && e.activeVoices() > 0; ++n) e.render (L.data(), R.data(), 441, nullptr, nullptr);
     return n * 0.01; };
 auto near = [] (double a, double b) { return a > b - 0.03 && a < b + 0.03; };
 CHECK (near (tail (16, 0), 0.26)); CHECK (near (tail (21, 0), 0.36)); CHECK (near (tail (58, 0), 1.40)); CHECK (near (tail (76, 0), 3.60));
 CHECK (near (tail (16, 63), 4.20));                                      // 16 + 63 = 79 -> 210 steps
 CHECK (tail (16, -63) < 0.02);                                           // offset limited at 0: at once
 std::printf (bad ? "envtime: %d failures\n" : "envtime: ok\n", bad); }
