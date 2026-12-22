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
#undef private
using namespace s760;
std::vector<uint8_t> B; int fails = 0;
int main()
{
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary); B.assign (std::istreambuf_iterator<char> (f), {});
    for (const char* pg : { "LoopSmooth", "TimeStretch", "Truncate", "AreaErase", "CutSplice", "BitConvert", "RateConvert", "CompExpand", "DigitalFilter", "Insert", "Mixing", "Combine" })
    {
        Ui u; u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.smpTarget = 0; u.setPage (pg);
        const auto orig = u.mem().samples[0];
        // make a change that Exec can apply
        u.trFrom = 2000; u.trTo = 6000; u.csFrom = 2000; u.csTo = 6000; u.bcFrom = 0; u.bcBit = 3; u.rcNew = 5; u.ceRatio = 300; u.ceThr = 10; u.ceNorm = true; u.tsRatio = 150; u.tsFrom = 1000; u.tsTo = 9000;
        u.inF1 = 1000; u.inT1 = 8000; u.inF2 = 0; u.inT2 = 3000; u.inFd1 = 10; u.mem().samples[0].loopSm = 50; u.dfCut = 20;
        const int ky = 195, kx[5] = { 40, 170, 300, 430, 560 };
        u.mouseDown (kx[4], ky, -1); u.mouseUp();
        for (int i = 0; i < 400; ++i) u.tick (20);
        if (u.svDialog()) { u.mouseDown (320, 120, -1); u.mouseUp(); }
        for (int i = 0; i < 400; ++i) u.tick (20);
        for (int r = 0; r < 3 && (u.svDialog() || u.opSt || u.tsSt || u.dfSt); ++r) { if (u.svDialog()) { std::printf ("  dialog: %s / %s\n", u.dlgHead.c_str(), u.tsMsg.c_str()); u.mouseDown (320, 120, -1); u.mouseUp(); } for (int i = 0; i < 400; ++i) u.tick (20); }
        const auto& a = u.mem().samples[0]; const bool changed = a.pcm != orig.pcm || a.words != orig.words;
        u.mouseDown (kx[3], ky, -1); u.mouseUp();
        const auto& b = u.mem().samples[0]; const bool back = b.pcm == orig.pcm && b.words == orig.words && b.susE == orig.susE && b.blocks == orig.blocks;
        std::printf ("%-13s exec changed %d  recover back %d  (bakIdx %d)\n", pg, changed, back, u.recIdx);
        if (changed && ! back) ++fails;
    }
    std::printf (fails ? "rec: %d failures\n" : "rec: ok\n", fails);
}
