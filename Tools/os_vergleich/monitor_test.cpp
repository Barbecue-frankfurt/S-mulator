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
// user rule 16.12.: what is shown is heard, whatever Play Performance says (patch / partial / sample pages play on every MIDI channel)
int main (int, char** argv) { std::ifstream f (argv[1], std::ios::binary); std::vector<uint8_t> B ((std::istreambuf_iterator<char> (f)), {});
 int bad = 0;
 Ui u; u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.selectPerf (0);
 PartCfg got[16]; u.onParts = [&] (const PartCfg* c) { for (int i = 0; i < 16; ++i) got[i] = c[i]; };
 auto snd = std::make_shared<DiskVolume> (u.mem());
 Engine e; e.prepare (44100); e.setSound (snd);
 auto voices = [&] (int ch, int note) { e.allOff(); e.setParts (got); uint8_t m[3] = { (uint8_t) (0x90 | ch), (uint8_t) note, 100 }; e.midi (m, 3);
                                        std::vector<float> L (64), R (64); e.render (L.data(), R.data(), 64, nullptr, nullptr); return e.activeVoices(); };
 // Patch page: a patch no part of the performance uses, keyboard on channel 5
 u.curPatch = 3; u.go ("PatchCommon"); u.syncEngine();
 CHECK (got[0].patch == 3 && got[0].omni); for (int i = 1; i < 16; ++i) CHECK (got[i].patch < 0 && got[i].partial < 0 && got[i].sample < 0);
 CHECK (voices (4, 60) > 0);
 // Partial page
 u.curPartial = 2; u.go ("PartialCommon"); u.syncEngine(); CHECK (got[0].partial == 2 && got[0].omni); CHECK (voices (9, 40) > 0);
 // Sample page
 u.smpTarget = 5; u.go ("Sampling"); u.syncEngine(); CHECK (got[0].sample == u.loopSample() && got[0].omni); CHECK (voices (0, 72) > 0);
 // Perform page: the performance again
 u.go ("PerfPlay1"); u.syncEngine(); CHECK (! got[0].omni && got[0].partial < 0 && got[0].sample < 0);
 std::printf (bad ? "monitor: %d failures\n" : "monitor: ok\n", bad); }
