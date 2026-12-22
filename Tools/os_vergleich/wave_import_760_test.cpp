#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <fstream>
#include <iterator>
#include <cmath>
#include <cstdio>
#define private public
#include "Source/Screen760/S760Ui.h"
#undef private
using namespace s760;
int bad = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++bad; } } while (0)
std::vector<std::vector<uint32_t>> shots;
void shot (Ui& u) { Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data()); shots.push_back (rgb); }
int main (int, char** argv)
{
    std::ifstream f (argv[1], std::ios::binary); std::vector<uint8_t> B ((std::istreambuf_iterator<char> (f)), {});
    Ui u; u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.ldIntSec = 300; u.selectPerf (0);
    { int t, i, c; CHECK (u.menuPos ("LoadWave", t, i, c) && t == 4 && i == 8); CHECK (! u.menuPos ("DiskVolDump", t, i, c)); }
    u.overlay = Ui::Overlay::TabMenu; u.menuTab = 4; u.menuCur = 8; u.hoverIdx = 8; shot (u); u.overlay = Ui::Overlay::None;
    u.go ("LoadWave"); CHECK (u.pageId == "LoadWave");
    bool asked = false; u.onOpenWave = [&] { asked = true; };
    u.mouseDown (40, 195, -1); CHECK (asked);
    asked = false; u.mouseDown (20 * 16, 5 * 8 + 4, -1); CHECK (asked);                 // click on [-----] = file dialog
    CHECK (u.wvRowAt (20 * 16, 9 * 8 + 4) == -1);                                         // without a file: only dashes, not selectable
    { int f0 = u.wvFreq; u.mouseDown (20 * 16, 9 * 8 + 4, -1); CHECK (u.wvFreq == f0); }
    u.wvImport(); CHECK (u.wvMsgErr);                         // no file
    std::vector<std::vector<float>> ch (2, std::vector<float> (48000));
    for (int i = 0; i < 48000; ++i) { ch[0][i] = 0.25f * std::sin (i * 0.05f); ch[1][i] = 0.5f * std::sin (i * 0.03f); }
    u.setWave (true, "/x/My_Strings C3.wav", ch, 48000);
    CHECK (u.wvName == "My Strings C3"); CHECK (u.wvStereo);
    u.mouseMove (20 * 16, 11 * 8 + 4); shot (u);
    const auto& v = u.mem(); const int ns = (int) v.samples.size(), np = (int) v.partials.size(), nk = (int) v.patchKey.size();
    const auto pl = u.wvPlan(); CHECK (pl.nch == 2);
    u.mouseDown (2 * 128 + 40, 195, -1);                      // F3 Load -> Confirmation (item 52)
    CHECK (u.wvAsk); u.mouseDown (330, 122, -1);              // No: load into the memory as it is
    CHECK (u.wvDone);
    CHECK ((int) u.mem().partials.size() >= np + 1); CHECK ((int) u.mem().patchKey.size() >= nk + 1);
    const auto& sl = u.mem().samples[(size_t) pl.slot]; const auto& sr = u.mem().samples[(size_t) pl.slot + 1];
    CHECK (sl.name == "My Strings C3 -L"); CHECK (sr.name == "My Strings C3 -R");
    CHECK (std::abs ((long) sl.pcm.size() - 44100) <= 2); CHECK (sl.loopMode == 2);
    int pk = 0; for (auto x : sr.pcm) pk = std::max (pk, std::abs ((int) x)); CHECK (pk > 32000);       // normalized
    const auto& pa = u.mem().partials.back(); CHECK (pa.smp[0] == pl.slot && pa.smp[1] == pl.slot + 1);
    CHECK (u.mem().patchKey.back()[0] == (int16_t) (u.mem().partials.size() - 1) && u.mem().patchKey.back()[87] == u.mem().patchKey.back()[0]);
    CHECK (u.mem().patchNames.back().size() == 16);
    shot (u);
    // mono, 22.05 kHz
    u.setWave (true, "Kick.wav", ch, 48000); u.mouseDown (20 * 16, 11 * 8 + 4, -1); CHECK (! u.wvStereo);
    u.mouseDown (20 * 16, 9 * 8 + 4, -1); CHECK (u.wvFreq == 1);
    u.wvImport(); const auto& m = u.mem().samples[(size_t) u.mem().partials.back().smp[0]];
    CHECK (m.name.substr (0, 4) == "Kick"); CHECK (std::abs ((long) m.pcm.size() - 22050) <= 2); CHECK (m.fcode == 3); CHECK (u.mem().partials.back().smp[1] == -1);
    // Create Partial / Create Patch, own names
    u.setWave (true, "Pad.wav", ch, 48000); CHECK (u.wvPartName == "Pad" && u.wvPatchName == "Pad");
    u.wvPatchName = "My Pad"; { const size_t np0 = u.mem().partials.size(), nk0 = u.mem().patchKey.size(); u.wvImport();
      CHECK (u.mem().partials.size() == np0 + 1 && u.mem().patchKey.size() == nk0 + 1); CHECK (u.mem().patchNames.back() == "My Pad          "); }
    u.mouseDown (20 * 16, 15 * 8 + 4, -1); CHECK (! u.wvMkPatch && u.wvMkPartial);
    { const size_t np0 = u.mem().partials.size(), nk0 = u.mem().patchKey.size(); u.wvImport(); CHECK (u.mem().partials.size() == np0 + 1 && u.mem().patchKey.size() == nk0); }
    u.mouseDown (20 * 16, 14 * 8 + 4, -1); CHECK (! u.wvMkPartial);
    { const size_t ns0 = u.mem().nSample, np0 = u.mem().partials.size(); u.wvImport(); CHECK ((size_t) u.mem().nSample == ns0 + 2 && u.mem().partials.size() == np0); }
    u.mouseDown (20 * 16, 15 * 8 + 4, -1); CHECK (u.wvMkPatch && u.wvMkPartial);
    // too long for the memory
    u.ldIntSec = 0.1; u.setWave (true, "Long.wav", ch, 48000); const size_t before = u.mem().samples.size(); u.wvImport(); CHECK (u.wvMsgErr && u.mem().samples.size() == before);
    std::ofstream o ("/tmp/wv_test.ppm", std::ios::binary); o << "P6\n640 " << 200 * shots.size() << "\n255\n";
    for (auto& r : shots) for (uint32_t c : r) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); }
    std::printf ("wavimp: %d wrong\n", bad); return bad != 0;
}
