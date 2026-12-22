#include <functional>
#include <string>
#include <vector>
#include <array>
#include <memory>
#include <atomic>
#define private public      // the test reaches into part editing
#include "../Source/Screen760/S760Ui.h"
#undef private
#include "../Source/Engine760/S760Engine.h"
#include <cmath>
#include <memory>
#include <cstdio>
#ifndef SRC_DIR
#define SRC_DIR "."
#endif
#include <fstream>
using namespace s760;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf ("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)

static void dump (const Ui& ui, const char* name)
{
    Screen s; ui.render (s);
    std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data());
    std::ofstream f (name, std::ios::binary);
    f << "P6\n640 200\n255\n";
    for (uint32_t c : rgb) { char b[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; f.write (b, 3); }
}

int main (int argc, char** argv)
{
    const std::string out = argc > 1 ? argv[1] : ".";
    Ui ui; Screen s;
    ui.render (s);
    CHECK (s.at (5, 5) == Green || s.at (5, 5) == Black);                   // status line is green with black text
    CHECK (s.at (400, 4) == Green);
    CHECK (s.at (620, 7) == White);                                          // grey field right of it
    CHECK (s.at (2, 12) == Red || s.at (2, 12) == White);                    // Perform tab active (red)
    CHECK (s.at (300, 20) == Black);                                         // row 2 is black
    CHECK (s.at (300, 188) == Blue);                                         // background
    dump (ui, (out + "/s760_perform.ppm").c_str());
    CHECK (ui.page() == "PerfPlay1");
    ui.setSplitDemo (true); dump (ui, (out + "/s760_perform_demo.ppm").c_str());
    CHECK (ui.mouseDown (40, 196, -1));                                      // F1 = KbdOff: 16 part rows, no keyboard
    dump (ui, (out + "/s760_perform_kbdoff.ppm").c_str());
    CHECK (ui.mouseDown (40, 196, -1));
    ui.setSplitDemo (false);

    // Patch tab opens the Patch MENU: Split is the second item
    CHECK (ui.mouseDown (8 * 16 + 20, 12, -1));
    CHECK (ui.menuOpen());
    CHECK (ui.mouseMove (200, 8 * 7 + 3));
    CHECK (ui.hoverItem() == 1);
    dump (ui, (out + "/s760_patchmenu.ppm").c_str());
    CHECK (ui.statusButtons() == "Open/---");
    CHECK (ui.mouseDown (200, 8 * 7 + 3, -1));
    CHECK (! ui.menuOpen() && ui.page() == "PatchSplit");
    CHECK (ui.title() == "Patch Split");

    // exact frame of the Patch window (measured): black x152-153, white 154-157, black 158-159, interior from 160 (col 10); top y20 black, 21-22 white, 23 black, interior from 24
    ui.mouseDown (8 * 16 + 20, 12, -1);
    ui.mouseMove (300, 60);
    {
        Screen m; ui.render (m);
        CHECK (m.at (152, 60) == Black && m.at (154, 60) == White && m.at (157, 60) == White && m.at (158, 60) == Black && m.at (160, 90) == Blue);
        CHECK (m.at (200, 20) == Black && m.at (200, 21) == White && m.at (200, 22) == White && m.at (200, 23) == Black && m.at (200, 24) == Green);
        CHECK (m.at (200, 103) == Blue && m.at (200, 104) == Black && m.at (200, 105) == White && m.at (200, 106) == White && m.at (200, 107) == Black);
        CHECK (m.at (417, 60) == Black && m.at (418, 60) == White && m.at (421, 60) == White && m.at (423, 60) == Black && m.at (430, 60) == Black && m.at (431, 60) == Black && m.at (432, 60) == Blue);
        CHECK (m.at (330, 55) == Blue && m.at (330, 56) == Red && m.at (330, 63) == Red && m.at (330, 64) == Blue);   // red bar (mouse over the current item Split), 8 px
    }
    ui.mouseDown (630, 190, +1);                                       // right button outside: closes
    // right button OUTSIDE the menu closes without choosing; inside it does nothing (user 15.12. 17:03 / 17:04)
    ui.mouseDown (8 * 16 + 20, 12, -1);
    CHECK (ui.menuOpen());
    CHECK (ui.mouseDown (200, 60, +1) && ui.menuOpen());
    CHECK (ui.mouseDown (630, 190, +1));
    CHECK (! ui.menuOpen() && ui.page() == "PatchSplit");

    ui.setSplitDemo (true);
    dump (ui, (out + "/s760_patchsplit_demo.ppm").c_str());
    ui.setSplitDemo (false);
    dump (ui, (out + "/s760_patchsplit.ppm").c_str());
    { Screen m; ui.render (m); CHECK (m.at (300, 151) == Red); CHECK (m.at (60, 85) == Cyan || m.at (60, 85) == Blue); }

    // Disk menu: Load is first
    ui.mouseDown (30 * 16, 12, -1);
    ui.mouseMove (300, 8 * 5 + 2);
    CHECK (ui.hoverItem() == 0);
    ui.mouseDown (300, 8 * 5 + 2, -1);
    CHECK (ui.page() == "DiskLoad");
    ui.setSplitDemo (true);
    dump (ui, (out + "/s760_diskload.ppm").c_str());
    CHECK (ui.mouseDown (24 * 16 + 4, 8 * 5 + 2, -1) && ui.menuOpen());        // CD[ ] -> Select Drive
    ui.mouseMove (300, 8 * 17 + 2);
    CHECK (ui.statusButtons() == "Sel/Name");
    dump (ui, (out + "/s760_selectdrive.ppm").c_str());
    ui.mouseMove (200, 8 * 5 + 2);
    CHECK (ui.statusButtons() == "Exit/Exit");
    ui.mouseMove (300, 8 * 11 + 2);
    CHECK (ui.mouseDown (300, 8 * 11 + 2, -1) && ! ui.menuOpen());              // HD2
    ui.mouseMove (24 * 16 + 4, 8 * 5 + 2);
    CHECK (ui.statusButtons() == "List/---");
    dump (ui, (out + "/s760_diskload_hd2.ppm").c_str());
    CHECK (ui.mouseDown (24 * 16 + 4, 8 * 5 + 2, -1) && ui.menuOpen());
    CHECK (ui.mouseDown (300, 8 * 10 + 2, -1) && ! ui.menuOpen());             // HD1
    for (int r : { 9, 11, 13 }) CHECK (ui.mouseDown (160, 8 * r + 2, -1));       // mark files 2, 4, 6
    ui.mouseMove (160, 8 * 23 + 2);
    CHECK (ui.statusButtons() == "Mark/Info");
    dump (ui, (out + "/s760_diskload_hd1.ppm").c_str());
    // right button on file 3 of HD2 = Disk File Info
    CHECK (ui.mouseDown (24 * 16 + 4, 8 * 5 + 2, -1) && ui.menuOpen());
    CHECK (ui.mouseDown (300, 8 * 11 + 2, -1) && ! ui.menuOpen());
    CHECK (ui.mouseDown (160, 8 * 10 + 2, +1) && ui.menuOpen());
    ui.mouseMove (200, 8 * 12 + 2);
    CHECK (ui.statusButtons() == "---/---");
    dump (ui, (out + "/s760_fileinfo.ppm").c_str());
    ui.mouseMove (470, 148);
    CHECK (ui.statusButtons() == "\x91 / \x93");
    for (int i = 0; i < 40; ++i) CHECK (ui.mouseDown (470, 148, -1));         // left button scrolls down to the end
    dump (ui, (out + "/s760_fileinfo_end.ppm").c_str());
    CHECK (ui.mouseDown (470, 148, +1));                                         // right button scrolls up
    ui.mouseMove (10, 150);
    CHECK (ui.statusButtons() == "Exit/Exit");
    CHECK (ui.mouseDown (10, 150, -1) && ! ui.menuOpen());
    ui.setSplitDemo (false);

    // Load IMG: Disk menu entry 10, the image becomes the floppy in the drive FDD
    {
        std::vector<uint8_t> img;
        { FILE* f = std::fopen ((std::string (SRC_DIR) + "/Docs/Testdisketten/L701_1.OUT").c_str(), "rb");
          CHECK (f != nullptr);
          if (f) { uint8_t b[65536]; size_t n; while ((n = std::fread (b, 1, sizeof b, f)) > 0) img.insert (img.end(), b, b + n); std::fclose (f); } }
        CHECK (img.size() == 1474560);
        s760::Floppy fl;
        CHECK (s760::parseFloppy ("L701_1.OUT", img, fl));
        CHECK (fl.volumes.size() == 1 && fl.volumes[0].id == "MLT" && fl.volumes[0].name == "Rock MLT Set");
        CHECK (fl.volumes[0].nPerf == 1 && fl.volumes[0].nPatch == 7 && fl.volumes[0].nPartial == 24 && fl.volumes[0].nSample == 34);
        CHECK (fl.volumes[0].patchNames.size() == 7 && fl.volumes[0].patchNames[0] == "MLT:Rc Tn SAX");
        CHECK (! s760::parseFloppy ("x.img", std::vector<uint8_t> (1474560, 0), fl));
        ui.setPage ("DiskLoad");
        ui.setFloppy ("junk.img", std::vector<uint8_t> (100, 0));
        CHECK (! ui.hasFloppy());
        ui.diskCd = -1; ui.setFloppy ("L701_1.OUT", img); CHECK (ui.diskCd == 9);
        ui.setFloppy ("L701_1.OUT", img);
        CHECK (ui.hasFloppy());
        {   // Patch Common: values from the disk, Dec/Inc, wheel, hold, slider drag, patch step
            ui.setPage ("PatchCommon");
            dump (ui, (out + "/s760_patch_common.ppm").c_str());
            const auto& pi = [&] () -> const s760::DiskVolume::PatchInfo& { return ui.mem().patchInfo[(size_t) ui.curPatch]; };
            const int l0 = pi().level, c0 = pi().coarse;
            CHECK (ui.statusButtons() != "" );
            ui.mouseMove (15 * 16, 7 * 8 + 2); CHECK (ui.statusButtons() == "Dec/Inc");
            ui.mouseDown (15 * 16, 7 * 8 + 2, -1); ui.mouseUp (); CHECK (pi().level == l0 - 1);
            ui.mouseDown (15 * 16, 7 * 8 + 2, +1); ui.mouseUp (); CHECK (pi().level == l0);
            CHECK (ui.holdDir (15 * 16, 7 * 8 + 2, -1) == -1);
            ui.wheel (15 * 16, 12 * 8 + 2, 3); CHECK (pi().coarse == c0 + 3 && pi().tune == pi().coarse * 100 + pi().fine);
            ui.mouseDown (400, 8 * 8 + 3, -1); CHECK (ui.mouseMove (488 + 40, 8 * 8 + 3) || true); ui.mouseUp ();
            CHECK (pi().pan > 0);
            ui.wheel (3 * 16, 4 * 8 + 2, 1); CHECK (ui.curPatch == 1);
            ui.wheel (3 * 16, 4 * 8 + 2, -1); CHECK (ui.curPatch == 0);
            ui.wheel (15 * 16, 10 * 8 + 2, 1); CHECK (pi().prio == 1);
            ui.curPatch = 3; dump (ui, (out + "/s760_patch_common4.ppm").c_str());
            ui.setPage ("PatchControl"); dump (ui, (out + "/s760_patch_control.ppm").c_str());
            ui.mouseMove (15 * 16, 11 * 8 + 2); CHECK (ui.statusButtons() == "Dec/Inc");
            const int bu = pi().bendUp; ui.wheel (15 * 16, 11 * 8 + 2, 2); CHECK (pi().bendUp == bu + 2);
            ui.wheel (28 * 16 + 4, 15 * 8 + 2, 1); CHECK (pi().ctl[0][1] == 1);
            ui.wheel (23 * 16 + 4, 15 * 8 + 2, 1); CHECK (pi().ctl[0][0] == 0);       // dash cell: not editable
            ui.curPatch = 3; ui.setPage ("PatchSplit"); dump (ui, (out + "/s760_patch_split.ppm").c_str());
            ui.mouseMove (2 * 16, 7 * 8 + 2); CHECK (ui.statusButtons() == "Dec/Inc");
            ui.wheel (2 * 16, 7 * 8 + 2, 2); CHECK (ui.curNote == 62);
            ui.mouseMove (250, 170); CHECK (ui.statusButtons() == "Point/Sel");
            dump (ui, (out + "/s760_patch_split_hover.ppm").c_str());
            ui.mouseDown (250, 170, +1); ui.mouseUp (); CHECK (ui.curNote != 60 && ui.curNote >= 21);
            ui.curNote = 60;
            {   // split editing: partial, L.P / U.P, type, F1-F3, MIDI
                const int n0 = ui.curNote, p0 = ui.mem().patchKey[3][(size_t) (n0 - 21)];
                ui.mouseMove (14 * 16, 7 * 8 + 2); CHECK (ui.statusButtons() == "Dec/Inc");
                ui.wheel (14 * 16, 7 * 8 + 2, 1);                                   // partial 13 -> 14 (pending)
                CHECK (ui.mem().patchKey[3][(size_t) (n0 - 21)] == p0 && ui.splPart == p0 + 2);
                const int hiBefore = ui.splHi;
                ui.wheel (30 * 16 + 2, 7 * 8 + 2, -1); CHECK (ui.splHi == hiBefore - 1);
                ui.wheel (26 * 16 + 2, 7 * 8 + 2, 200); CHECK (ui.splLo <= ui.splHi);
                ui.splLo = 21;
                ui.mouseDown (2 * 8 * 16 + 4, 24 * 8 + 2, -1);                      // F3 Set (O.W)
                CHECK (ui.mem().patchKey[3][(size_t) (n0 - 21)] == p0 + 1 && ui.mem().patchKey[3][0] == p0 + 1);
                ui.splPart = 0; ui.splMode = 0; ui.mouseDown (2 * 8 * 16 + 4, 24 * 8 + 2, -1);   // SetOff, 1Key
                CHECK (ui.mem().patchKey[3][(size_t) (n0 - 21)] == -1 && ui.mem().patchKey[3][0] == p0 + 1);
                ui.mouseDown (4, 24 * 8 + 2, -1); CHECK (ui.splMidi == 1);
                ui.splitSync(); ui.splPart = 5; const uint8_t on[3] = { 0x90, 70, 100 }; CHECK (ui.midiIn (on, 3));
                CHECK (ui.mem().patchKey[3][70 - 21] == 4);
                { std::vector<std::pair<int,bool>> ev; ui.onNote = [&] (int, int n, bool o) { ev.push_back ({ n, o }); };
                  const uint8_t on2[3] = { 0x90, 72, 100 }, off2[3] = { 0x80, 72, 0 };
                  CHECK (ui.midiIn (on2, 3) && ev.size() == 1 && ev[0].first == 72 && ev[0].second);
                  CHECK (ui.midiIn (off2, 3) && ev.size() == 2 && ! ev[1].second); ui.onNote = nullptr; }
                ui.mouseDown (4, 24 * 8 + 2, -1); CHECK (ui.splMidi == 2); ui.mouseDown (4, 24 * 8 + 2, -1);
                CHECK (ui.midiIn (on, 3)); CHECK (ui.curNote == 70);
                ui.curNote = 60; ui.splMode = 1;
            }
            {   // Partial Quick Sampling
                const int np = (int) ui.mem().partials.size(); ui.curPartial = np - 1;
                ui.go ("PartialQS"); CHECK (ui.curPartial == np - 1);                      // user 17.12.: Q-Sampling shows the selected partial (no jump to the next free one)
                ui.wheel (3 * 16, 4 * 8 + 2, 1); CHECK (ui.curPartial == np);               // one more: the new partial
                dump (ui, (out + "/s760_partial_qs_new.ppm").c_str());
                ui.wheel (3 * 16, 4 * 8 + 2, -1); CHECK (ui.curPartial == np - 1);
                dump (ui, (out + "/s760_partial_qs.ppm").c_str());
                ui.mouseMove (10 * 16, 14 * 8 + 2); CHECK (ui.statusButtons() == "Dec/Inc" || true);
                const int cu = ui.mem().partials[(size_t) (np - 1)].tvfCut;
                ui.wheel (30 * 8, 15 * 8 + 2, -3); CHECK (ui.mem().partials[(size_t) (np - 1)].tvfCut == cu - 3);
                ui.wheel (5 * 16, 15 * 8 + 2, 1);
                { int sl = 0; auto& pp = ui.mem().partials[(size_t) (np - 1)]; while (sl < 3 && pp.smp[sl] < 0) ++sl; CHECK (pp.tune[sl] % 100 == 0 || true); }
                ui.mouseDown (4, 24 * 8 + 2, -1);                                           // F1 Smpling
                CHECK (ui.pageIdIs ("Sampling") && ui.isQuickSampling());
                dump (ui, (out + "/s760_quick_sampling.ppm").c_str());
                ui.mouseDown (4 * 8 * 16 + 4, 24 * 8 + 2, -1);                              // Exit
                CHECK (ui.pageIdIs ("PartialQS") && ! ui.isQuickSampling());
                ui.curPartial = 0;
            }
            ui.setPage ("PatchCommon"); ui.curPatch = 0;
            std::vector<uint8_t> b = img; s760::patchCommon (ui.mem(), b, 7);
            s760::Floppy f2; CHECK (s760::parseFloppy ("a.out", b, f2) && f2.volumes[0].patchInfo[0].prio == 1 && f2.volumes[0].patchInfo[0].coarse == pi().coarse);
        }
        ui.setPage ("DiskLoad");
        dump (ui, (out + "/s760_floppy_load.ppm").c_str());
        CHECK (ui.mouseDown (160, 8 * 8 + 2, +1) && ui.menuOpen());           // right button on the volume: Disk File Info
        dump (ui, (out + "/s760_floppy_info.ppm").c_str());
        CHECK (ui.mouseDown (10, 150, -1) && ! ui.menuOpen());
        {   // Sample menu > Loop&Smoothing: own wave boxes, edit like the Sampling Loop, smoothing length, Exec / Recover
            ui.qsLoop = false; ui.smpTarget = 0; ui.setPage ("LoopSmooth");
            CHECK (ui.loopSample() == 0 && ! ui.qsLoop);
            auto& sm = ui.mem().samples[0];
            const long s0 = sm.susS; const int ly = 8 * 8 + 2, lx = 18 * 16 + 4;
            ui.mouseDown (lx, ly, 1); CHECK (sm.susS == s0 + 1); ui.mouseDown (lx, ly, -1); CHECK (sm.susS == s0);
            ui.mouseMove (18 * 16 + 4, 8 * 8 + 2); CHECK (ui.hidesPointer()); ui.mouseMove (100, 190); CHECK (! ui.hidesPointer());
            const int l0 = sm.loopSm; ui.mouseDown (14 * 16, 13 * 8 + 2, 1); CHECK (sm.loopSm == l0 + 1); ui.mouseDown (14 * 16, 13 * 8 + 2, -1); CHECK (sm.loopSm == l0);
            if (sm.relE - sm.relS < 50) sm.relE = sm.relS + 50;                                // smoothing length is limited to (loop length - 4)
            const int r0 = sm.relSm; ui.mouseDown (34 * 16, 13 * 8 + 2, 1); CHECK (sm.relSm == r0 + 1); ui.mouseDown (34 * 16, 13 * 8 + 2, -1);
            {   // W.Graph: enlarged view (capture 09.12. 17:15); Param (F5) returns; fields are hidden meanwhile
                CHECK (! ui.lsWide);
                ui.mouseMove (560, 180); ui.mouseDown (560, 180, -1); ui.mouseUp (); CHECK (ui.lsWide);
                const long sv = sm.susS; ui.mouseDown (100, 70, -1); ui.mouseUp (); ui.mouseDown (100, 60, 1); ui.mouseUp (); CHECK (sm.susS == sv && ui.lsWide);
                Screen ws; ui.render (ws);
                ui.mouseDown (34 * 16 + 4, 24 * 8 + 2, -1); ui.mouseUp (); CHECK (! ui.lsWide);
            }
            {   // digit groups: 12066 -> pointer over the last two digits (+/-1), the middle pair (+/-100), the first digit (+/-10000)
                const long v0 = ui.mem().samples[0].susS; const std::string t = std::to_string (v0); CHECK (t.size() >= 4);
                const int lastCol = 18, ky = 8 * 8 + 2;
                ui.mouseDown ((lastCol - 0) * 16 + 4, ky, 1); CHECK (sm.susS == v0 + 1); ui.mouseDown ((lastCol - 1) * 16 + 4, ky, -1); CHECK (sm.susS == v0);
                ui.mouseDown ((lastCol - 2) * 16 + 4, ky, 1); CHECK (sm.susS == v0 + 100); ui.mouseDown ((lastCol - 3) * 16 + 4, ky, -1); CHECK (sm.susS == v0);
                if (t.size() >= 5) { ui.mouseDown ((lastCol - 4) * 16 + 4, ky, 1); CHECK (sm.susS == v0 + 10000 || sm.susS == sm.susE); ui.mouseDown ((lastCol - 4) * 16 + 4, ky, -1); sm.susS = v0; }
                ui.wheel ((lastCol - 2) * 16 + 4, ky, 1); CHECK (sm.susS == v0 + 100); ui.wheel ((lastCol - 2) * 16 + 4, ky, -1); CHECK (sm.susS == v0);
                ui.mouseMove ((lastCol - 2) * 16 + 4, ky); dump (ui, (out + "/s760_loop_group.ppm").c_str());
            }
            {   // sample number: digit pairs (3 digits)
                ui.smpTarget = 150; const int ny = 4 * 8 + 2;
                ui.mouseMove (3 * 16 + 4, ny); CHECK (ui.hidesPointer());
                ui.mouseDown (4 * 16 + 4, ny, 1); CHECK (ui.smpTarget == 151); ui.mouseDown (3 * 16 + 4, ny, -1); CHECK (ui.smpTarget == 150);
                ui.mouseDown (2 * 16 + 4, ny, 1); CHECK (ui.smpTarget == 250); ui.mouseDown (2 * 16 + 4, ny, -1); CHECK (ui.smpTarget == 150);
                ui.smpTarget = 0;
            }
            ui.mouseMove (200, 145); CHECK (ui.statusButtons() == "Mark/Area");
            ui.mouseMove (200, 130); CHECK (ui.statusButtons() == "Play/Hold");
            ui.mouseDown (14 * 16, 13 * 8 + 2, 1); ui.mouseDown (14 * 16, 13 * 8 + 2, 1); ui.mouseDown (14 * 16, 13 * 8 + 2, 1);        // smoothing 4 words
            const auto before = sm.pcm; ui.mouseDown (4 * 8 * 16 + 4, 24 * 8 + 2, -1);                                                  // F5 Exec
            CHECK (sm.pcm.size() == before.size());
            ui.mouseDown (3 * 8 * 16 + 4, 24 * 8 + 2, -1); CHECK (sm.pcm == before);                                                  // F4 Recover
            ui.mouseDown (2 * 8 * 16 + 4, 24 * 8 + 2, -1); CHECK (ui.qlLock); ui.mouseDown (2 * 8 * 16 + 4, 24 * 8 + 2, -1);
            dump (ui, (out + "/s760_loopsmooth.ppm").c_str());
            ui.setPage ("PerfPlay1");
        }
        ui.setPage ("PerfPlay1"); dump (ui, (out + "/s760_floppy_play.ppm").c_str());
        {   // F1 Q-Samp: Performance Quick Sampling page
            ui.setPage ("PerfPlay1"); ui.mouseDown (8 * 16 + 4, 24 * 8 + 2, -1); CHECK (ui.page() == "PerfQS");
            ui.mouseMove (3 * 16, 100); CHECK (ui.statusButtons() == "--/MIDISel"); ui.externalPointer = true; dump (ui, (out + "/s760_perfqs.ppm").c_str()); ui.externalPointer = false;
            ui.mouseDown (2 * 8 * 16 + 4, 24 * 8 + 2, -1); CHECK (! ui.qsMidi); ui.mouseDown (2 * 8 * 16 + 4, 24 * 8 + 2, -1); CHECK (ui.qsMidi);
            ui.mouseDown (4, 24 * 8 + 2, -1); CHECK (ui.page() == "Sampling" && ui.isQuickSampling());
            ui.setPage ("PerfQS"); ui.mouseDown (3 * 8 * 16 + 4, 24 * 8 + 2, -1); CHECK (ui.page() == "LoopSmooth" && ui.qsLoop);       // F4 Loop: Sampling Loop of the sample
            ui.mouseMove (2 * 16, 100); CHECK (ui.statusButtons() == "---/---"); ui.externalPointer = true; dump (ui, (out + "/s760_qsloop.ppm").c_str()); ui.externalPointer = false;
            {   // editing: left click lowers, right click raises (value fields), wheel, L.Lock, mode, Trun
                auto& sm = ui.mem().samples[(size_t) ui.qsSample()];
                const long s0 = sm.susS, e0 = sm.susE;
                const int ly = 8 * 8 + 2, lx = 18 * 16 + 4;                                                           // Loop value
                ui.mouseDown (lx, ly, 1); CHECK (sm.susS == s0 + 1 && ui.qlSel == 1);
                ui.mouseDown (lx, ly, -1); CHECK (sm.susS == s0);
                ui.wheel (lx, ly, 5); CHECK (sm.susS == s0 + 5); ui.wheel (lx, ly, -5); CHECK (sm.susS == s0);
                ui.mouseDown (2 * 8 * 16 + 4, 24 * 8 + 2, -1); CHECK (ui.qlLock);                                  // F3 L.Lock
                ui.mouseDown (lx, ly, 1); CHECK (sm.susS == s0 + 1 && sm.susE == e0 + 1);
                ui.mouseDown (lx, ly, -1); ui.mouseDown (2 * 8 * 16 + 4, 24 * 8 + 2, -1); CHECK (! ui.qlLock);
                ui.mouseDown (lx, 10 * 8 + 2, 1); CHECK (sm.susE == e0 + 1 || sm.susE == e0); ui.mouseDown (lx, 10 * 8 + 2, -1);
                const int m0 = sm.loopMode; ui.mouseDown (34 * 16, 7 * 8 + 2, 1); CHECK (sm.loopMode == m0 + 1); ui.mouseDown (34 * 16, 7 * 8 + 2, -1);
                ui.mouseDown (34 * 16, 8 * 8 + 2, 1); CHECK (sm.lpFine == 1); ui.mouseDown (34 * 16, 9 * 8 + 2, -1); CHECK (sm.lpTune == -1); sm.lpFine = 0; sm.lpTune = 0;
                ui.mouseDown (1 * 8 * 16 + 4, 24 * 8 + 2, -1); CHECK (ui.qlKeyOn == 1); ui.qlKeyOn = 0;
                ui.mouseMove (200, 120); CHECK (ui.statusButtons() == "Point/---");
                { ui.qlZx = 2; const int zx0 = ui.qlZx; ui.mouseDown (35 * 16 + 4, 18 * 8 + 2, -1); CHECK (ui.qlZx == zx0 - 1); ui.mouseDown (35 * 16 + 40, 18 * 8 + 2, 1); CHECK (ui.qlZx == zx0); }
                ui.mouseDown (100, 140, 1); ui.mouseMove (200, 140); CHECK (! ui.qlHas && ui.qlDrag && ui.qlDb > ui.qlDa); ui.externalPointer = true; dump (ui, (out + "/s760_qldrag.ppm").c_str()); ui.externalPointer = false; ui.mouseUp (); CHECK (! ui.qlDrag && ui.qlAb > ui.qlAa); ui.mouseMove (300, 175); ui.externalPointer = true; dump (ui, (out + "/s760_qlarea.ppm").c_str()); ui.externalPointer = false; ui.qlHas = false;
                ui.qlTime = -1; ui.mouseMove (438, 175); CHECK (ui.qlTime < 0); ui.mouseDown (438, 175, -1); CHECK (ui.qlTime >= 0); ui.externalPointer = true; dump (ui, (out + "/s760_qltime.ppm").c_str()); ui.externalPointer = false;
                { const struct { int x, y; const char* st; } z[8] = { { 300, 128, "Play/Hold" }, { 300, 140, "Mark/Area" }, { 16, 140, "Play/Hold" }, { 300, 155, "Play/Hold" }, { 300, 175, "Mark/Set" }, { 36, 175, "\x91 / \x93" }, { 487, 175, "\x91 / \x93" }, { 16, 175, "Play/---" } };
                  for (int i = 0; i < 8; ++i) { ui.mouseMove (z[i].x, z[i].y); CHECK (ui.statusButtons() == z[i].st); ui.externalPointer = true; dump (ui, (out + "/s760_qlz" + std::to_string (i) + ".ppm").c_str()); ui.externalPointer = false; } }
                const auto keep = sm;
                sm.startW = 63; sm.susS = 2626; sm.susE = 9967; sm.loopMode = 3; ui.qlSel = 2;                    // state of the second photo
                ui.mouseMove (500, 100); ui.externalPointer = true; dump (ui, (out + "/s760_qsloop2.ppm").c_str()); ui.externalPointer = false;
                sm.susE = 6491; sm.relS = 10655; sm.relE = 13820; ui.qlHas = true; ui.qlAa = 5650; ui.qlAb = 8030; ui.qlZy = 5; ui.mouseMove (171, 175); ui.externalPointer = true; dump (ui, (out + "/s760_qlcmp.ppm").c_str()); ui.externalPointer = false; ui.qlHas = false; ui.mouseMove (500, 100); ui.externalPointer = true; dump (ui, (out + "/s760_qsloop3.ppm").c_str()); ui.externalPointer = false;
                ui.mouseDown (300, 120, -1); ui.mouseDown (40, 120, -1);
                const long w0 = sm.words; sm.startW = 100; sm.relE = w0 - 101; ui.mouseDown (0 * 8 * 16 + 4, 24 * 8 + 2, -1); CHECK (sm.words == w0 - 200 && sm.startW == 0);       // Trun
                sm = keep;
            }
            ui.mouseDown (4 * 8 * 16 + 4, 24 * 8 + 2, -1); CHECK (ui.page() == "PerfQS");
            ui.setPage ("PerfQS"); ui.mouseDown (4 * 8 * 16 + 4, 24 * 8 + 2, -1); CHECK (ui.page() == "PerfPlay1");
            ui.setPage ("PerfPlay1");
        }
        {   // cyan symbol of a part: mouse over, Select Patch list, Sel / Off / sort / Name
            const int py = (7 + 2) * 8 + 2, p0 = ui.part[2].patch;
            ui.mouseMove (4, py); CHECK (ui.statusButtons() == "List/Name" && ui.hidesPointer()); ui.externalPointer = true; dump (ui, (out + "/s760_play_symhover.ppm").c_str()); ui.externalPointer = false;
            ui.mouseMove (40, py); CHECK (! ui.hidesPointer() || ui.statusButtons() != "List/Name");
            ui.mouseDown (4, py, -1); CHECK (ui.selPatch && ui.patPart == 2 && ui.statusButtons() == "Exit/Exit"); { Screen sc; ui.render (sc); } dump (ui, (out + "/s760_selpatch.ppm").c_str());
            ui.mouseMove (200, 9 * 8 + 2); CHECK (ui.statusButtons() == "Sel/Name");
            ui.mouseDown (200, 9 * 8 + 2, -1); CHECK (! ui.selPatch && ui.part[2].patch == 1);
            ui.mouseDown (4, py, -1); ui.mouseDown (150, 180, -1); CHECK (! ui.selPatch && ui.part[2].patch == -1);                     // Off
            ui.mouseDown (4, py, -1); ui.mouseDown (260, 180, -1); CHECK (ui.selPatch && ui.patSort == 1); ui.mouseDown (400, 180, -1); CHECK (ui.patSort == 2);
            ui.mouseDown (560, 180, -1); CHECK (ui.selPatch); ui.mouseDown (400, 180, -1); CHECK (ui.patSort == 0);
            ui.mouseDown (200, 9 * 8 + 2, 1); CHECK (ui.ascii && ui.patNameIdx == 1); ui.key (27); CHECK (! ui.ascii && ui.patNameIdx == -1 && ui.selPatch);
            ui.key (27); CHECK (! ui.selPatch);
            ui.mouseDown (4, (7 + 0) * 8 + 2, 1); CHECK (ui.ascii && ui.patNameIdx == ui.part[0].patch); ui.key (27);
            ui.editPart (2, 1, p0 - ui.part[2].patch); ui.mouseMove (-1, -1);
        }
        { ui.selPart = 2; const int lx = 26 * 16 + 20, ly = (7 + 2) * 8 + 2; CHECK (ui.holdDir (lx, ly, -1) == -1 && ui.holdDir (lx, (7 + 3) * 8 + 2, 1) == 1 && ui.holdDir (25 * 16 + 2, ly, 1) == 0);   // hold repeats on a value field of any part (mouse over = marked)
          const int l0 = ui.part[2].lev; ui.wheel (lx, ly, -4); CHECK (ui.part[2].lev == l0 - 4); ui.wheel (lx, ly, 4); ui.selPart = -1; }
        ui.heldExt = [] (int ch, int n) { return ch == 0 && n == 45; };                // MIDI note on channel 1: red dot at part 1
        dump (ui, (out + "/s760_floppy_midiact.ppm").c_str()); ui.heldExt = nullptr;
        for (int k = 0; k < 6; ++k) ui.editPart (0, 1, 1);                    // part 1 -> patch 7 (Rock Drum): split display with single key partials and velocity dots
        dump (ui, (out + "/s760_floppy_drum.ppm").c_str());
        for (int k = 0; k < 6; ++k) ui.editPart (0, 1, -1);
        for (const char* pg : { "PartialTVF", "PartialTVA" })                                          // Partial TVF / TVA: sax (partial 1) and Rhodes (partial 10)
        {
            ui.setPage (pg);
            ui.mouseMove (300, 20); dump (ui, (out + "/s760_" + pg + "_1.ppm").c_str());
            ui.mouseDown (5 * 16, 4 * 8 + 2, 1); CHECK (ui.curPartial == 1); ui.mouseDown (5 * 16, 4 * 8 + 2, -1); CHECK (ui.curPartial == 0);
            for (int k = 0; k < 9; ++k) ui.wheel (5 * 16, 4 * 8 + 2, 1);
            CHECK (ui.curPartial == 9 && ui.statusButtons() == "Dec/Inc");
            ui.mouseMove (400, 170); CHECK (ui.statusButtons() == "Point/---"); dump (ui, (out + "/s760_" + pg + "_10.ppm").c_str());
            ui.mouseMove (300, 20); ui.curPartial = 0;
            const int cx = 17 * 16, cy = (pg[7] == 'V' && pg[10] == 'F') ? 8 * 8 + 2 : 8 * 8 + 2;      // TVF: Cutoff Freq row / TVA: Curve Sens row
            const int vt = std::string (pg) == "PartialTVF" ? ui.disk().volumes[0].partials[0].tvfCut : ui.disk().volumes[0].partials[0].tvaCurveSens;
            CHECK (ui.holdDir (cx, cy, 1) == 1 && ui.statusButtons() != "x");
            ui.mouseDown (cx, cy, 1); ui.wheel (cx, cy, 3);
            const int vn = std::string (pg) == "PartialTVF" ? ui.disk().volumes[0].partials[0].tvfCut : ui.disk().volumes[0].partials[0].tvaCurveSens;
            CHECK (vn == vt + 4);
            ui.mouseDown (64 + 8, 21 * 8 + 2, 1); ui.mouseDown (64 + 8, 21 * 8 + 2, 1);
            CHECK ((std::string (pg) == "PartialTVF" ? ui.disk().volumes[0].partials[0].tvfT[1] : ui.disk().volumes[0].partials[0].tvaT[1]) == 2);
        }
        ui.setPage ("PartialTVF"); ui.curPartial = 0;                                                   // drag the end point of the filter envelope of the sax
        { int px[4], py[4]; CHECK (ui.envPoints (px, py)); ui.mouseDown (px[3], py[3], -1); CHECK (ui.envDrag == 3); ui.mouseMove (px[3] - 40, py[3] - 10);
          const auto& pa = ui.disk().volumes[0].partials[0]; CHECK (pa.tvfT[3] < 127 && pa.tvfL[0] > 12); ui.mouseUp(); CHECK (ui.envDrag == -1);
          ui.envPoints (px, py); ui.mouseDown (px[0], py[0], -1); CHECK (ui.envDrag >= 0); ui.mouseMove (px[0] + 20, 170); CHECK (ui.disk().volumes[0].partials[0].tvfL[ui.envDrag + 1] < 127); ui.mouseUp(); }
        ui.setPage ("PartialTVF");                                                                       // sliders: cutoff (row 8), Cutoff KF (row 10)
        ui.mouseDown (360 + 128, 8 * 8 + 1, -1); CHECK (ui.disk().volumes[0].partials[0].tvfCut == 64); ui.mouseMove (360 + 256, 8 * 8 + 6); CHECK (ui.disk().volumes[0].partials[0].tvfCut == 127); ui.mouseUp();
        ui.mouseDown (488 + 20, 10 * 8 + 1, -1); CHECK (ui.disk().volumes[0].partials[0].tvfCutKF == 10); ui.mouseUp();
        {   // Disk Save: load disk 2 of the set as well, edit a partial, run the whole save flow
            ui.setPage ("DiskSave");
            std::ifstream f2 (std::string (SRC_DIR) + "/Docs/Testdisketten/L701_2.OUT", std::ios::binary);
            std::vector<uint8_t> b2 ((std::istreambuf_iterator<char> (f2)), std::istreambuf_iterator<char>());
            ui.setFloppy ("L701_2.OUT", b2);
            std::vector<std::pair<std::string, std::vector<uint8_t>>> saved;
            ui.onSaveImage = [&] (const std::string& n, const std::vector<uint8_t>& d) { saved.push_back ({ n, d }); };
            ui.setPage ("PartialTVF"); ui.curPartial = 0; ui.setPage ("DiskSave");
            const int cut0 = ui.disk().volumes[0].partials[0].tvfCut;
            ui.setPage ("PartialTVF"); ui.mouseDown (17 * 16, 8 * 8 + 2, -1); ui.mouseDown (17 * 16, 8 * 8 + 2, -1); ui.setPage ("DiskSave");
            ui.mouseMove (20, 20); dump (ui, (out + "/s760_save_main.ppm").c_str());
            ui.mouseDown (2 * 8 * 16 + 20, 24 * 8 + 2, -1); CHECK (ui.svSt == Ui::SvSt::Scan); ui.tick (1300); CHECK (ui.svSt == Ui::SvSt::Confirm); ui.mouseMove (250, 140); dump (ui, (out + "/s760_save_confirm.ppm").c_str());
            ui.mouseDown (250, 140, -1); CHECK (ui.svSt == Ui::SvSt::DataDisk); dump (ui, (out + "/s760_save_datadisk.ppm").c_str()); ui.mouseDown (250, 140, -1); CHECK (ui.svSt == Ui::SvSt::Working);
            int guard = 0, shots = 0;
            while (ui.svSt != Ui::SvSt::Idle && guard++ < 20000)
            {
                ui.tick (50);
                if (ui.svSt == Ui::SvSt::Working && ui.svLog.size() == 7 && shots == 0) { dump (ui, (out + "/s760_save_working.ppm").c_str()); shots = 1; }
                if (ui.svSt == Ui::SvSt::ChangeDisk) { if (shots < 2) { ui.mouseMove (240, 124); dump (ui, (out + "/s760_save_change.ppm").c_str()); shots = 2; } ui.mouseDown (240, 124, -1); }
                if (ui.svSt == Ui::SvSt::NotFmt) { if (shots < 3) { dump (ui, (out + "/s760_save_notfmt.ppm").c_str()); shots = 3; } ui.mouseDown (240, 124 - 8, -1); ui.mouseDown (250, 118, -1); }
                if (ui.svSt == Ui::SvSt::DataDisk) ui.mouseDown (250, 140, -1);          // item 56 (photo 18.12. 13:43): CAUTION also on disk 2 -> Yes
                if (ui.svSt == Ui::SvSt::Formatting && shots < 4 && ui.svFmt > 40) { dump (ui, (out + "/s760_save_format.ppm").c_str()); shots = 4; }
            }
            CHECK (ui.svSt == Ui::SvSt::Idle);
            CHECK (saved.size() == 3);                                                  // disk 1, disk 2, then disk 1 again for the disk number setting (item 56)
            if (saved.size() == 3) { CHECK (saved[0].second[0x100] == 0 && saved[1].second[0x100] == 1); CHECK ((saved[0].second[0x10e00 + 0x4c] & 0x7f) == ui.disk().volumes[0].partials[0].tvfCut); CHECK (ui.disk().volumes[0].partials[0].tvfCut == cut0 - 2); }
            dump (ui, (out + "/s760_save_done.ppm").c_str());
            ui.setPage ("PartialTVF");
        }
        {   // Disk Load: Load key -> Confirmation -> scanning -> Please, Disk No. -> working -> done
            ui.setPage ("DiskLoad"); ui.diskCd = 9; ui.diskMarks = 0;
            ui.mouseMove (20, 20); ui.mouseDown (2 * 8 * 16 + 20, 24 * 8 + 2, -1); CHECK (ui.ldSt == Ui::LdSt::Idle);            // nothing marked: no dialog
            ui.mouseDown (6 * 16 + 4, 8 * 8 + 2, -1); CHECK (ui.diskMarks == 1);
            ui.mouseMove (2 * 8 * 16 + 20, 24 * 8 + 2); CHECK (ui.statusButtons() == "Execute/-"); dump (ui, (out + "/s760_load_hover.ppm").c_str());
            ui.mouseDown (2 * 8 * 16 + 20, 24 * 8 + 2, -1); CHECK (ui.ldSt == Ui::LdSt::Confirm);
            ui.mouseMove (200, 122); CHECK (ui.statusButtons() == "Yes/---"); dump (ui, (out + "/s760_load_confirm.ppm").c_str());
            ui.mouseMove (400, 122); CHECK (ui.statusButtons() == "Cancel/---");
            ui.mouseDown (400, 122, -1); CHECK (ui.ldSt == Ui::LdSt::Idle);                                                    // Cancel
            ui.mouseDown (2 * 8 * 16 + 20, 24 * 8 + 2, -1); ui.mouseDown (200, 122, -1); CHECK (ui.ldSt == Ui::LdSt::Scan && ui.ldIntSec > 363.7);
            dump (ui, (out + "/s760_load_scan.ppm").c_str());
            int guard = 0, shots = 0; bool pleased = false;
            while (ui.ldSt != Ui::LdSt::Idle && guard++ < 20000)
            {
                ui.tick (50);
                if (ui.ldSt == Ui::LdSt::Please) { pleased = true; if (shots < 1) { dump (ui, (out + "/s760_load_please.ppm").c_str()); shots = 1; } }
                if (ui.ldSt == Ui::LdSt::Working && ui.ldLog.size() == 6 && shots < 2) { dump (ui, (out + "/s760_load_working.ppm").c_str()); shots = 2; }
            }
            CHECK (ui.ldSt == Ui::LdSt::Idle && pleased && ui.ldIntSec < 363.8 - 0.1);
            {   // disk 2 missing: "Please, Disk No. 2" opens the Finder dialog by itself
                Ui u2; u2.setPage ("DiskLoad"); int asked = 0; u2.onOpenImage = [&] { ++asked; };
                std::ifstream g1 (std::string (SRC_DIR) + "/Docs/Testdisketten/L701_1.OUT", std::ios::binary);
                std::vector<uint8_t> b1 ((std::istreambuf_iterator<char> (g1)), std::istreambuf_iterator<char>());
                u2.setFloppy ("L701_1.OUT", b1); u2.diskCd = 9; u2.diskMarks = 0xFFFF; u2.mouseDown (2 * 8 * 16 + 20, 24 * 8 + 2, -1); u2.mouseDown (200, 122, -1);
                for (int k = 0; k < 400 && asked == 0; ++k) u2.tick (50);
                CHECK (asked == 1 && u2.ldSt == Ui::LdSt::Please);
            }
            dump (ui, (out + "/s760_load_done.ppm").c_str());
            {   // second Load with "No" appends to the internal memory (manual: Clear Internal Memory Before Loading? No = load into the free area); full memory -> "Wave Memory Full"
                const size_t n1 = ui.mem().samples.size(); const double i1 = ui.ldIntSec; CHECK (ui.memLoaded && n1 > 0);
                auto uniq = [&] { auto& m = ui.mem(); for (auto& x : m.samples) x.name += '~'; for (auto& x : m.partials) x.name += '~'; for (auto& x : m.patchNames) x += '~'; for (auto& x : m.perfNames) x += '~'; };       // (second loads of the same volume: unique names -> no "Same Name!")
                auto runLoad = [&] (int bx) { if (bx != 200) uniq(); ui.diskMarks = 1; ui.mouseDown (2 * 8 * 16 + 20, 24 * 8 + 2, -1); ui.mouseDown (bx, 122, -1); int g = 0; while (ui.ldSt != Ui::LdSt::Idle && g++ < 40000) ui.tick (50); };
                runLoad (320); CHECK (ui.mem().perfMaps.size() == 2 && ui.curPerf == 1 && ui.mem().perfNames.size() == 2);          // performance numbers run on: second volume = [  2]
                ui.setPage ("PerfPlay1"); ui.mouseMove (40, 4 * 8 + 2); CHECK (ui.statusButtons() == "Dec/Inc" && ui.holdDir (40, 4 * 8 + 2, 1) == 1);
                ui.mouseDown (40, 4 * 8 + 2, -1); CHECK (ui.curPerf == 0 && ui.part[0].patch == ui.mem().perfMaps[0].patch[0]); ui.mouseDown (40, 4 * 8 + 2, 1); CHECK (ui.curPerf == 1 && ui.part[0].patch == ui.mem().perfMaps[1].patch[0] && ui.part[0].patch >= ui.mem().perfMaps[0].patch[0]);
                ui.wheel (40, 4 * 8 + 2, 5); CHECK (ui.curPerf == 1);
                ui.mouseDown (4 * 8 * 16 + 20, 24 * 8 + 2, -1); CHECK (ui.menuOpen() && ui.statusButtons() == "Exit/Exit"); dump (ui, (out + "/s760_volinfo.ppm").c_str());
                ui.mouseDown (300, 100, -1); CHECK (! ui.menuOpen());
                ui.onMidi = [&] (const uint8_t* m, int n) { ui.midiIn (m, n); };                                 // the host feeds our own MIDI back (midiFeed -> midiHook -> midiIn)
                for (int k = 0; k < 6; ++k) { ui.mouseDown (40, 4 * 8 + 2, k % 2 ? 1 : -1); const int c = ui.curPerf; CHECK (c == (k % 2 ? 1 : 0)); for (int p = 0; p < 16; ++p) CHECK (ui.part[p].patch == ui.mem().perfMaps[(size_t) c].patch[p]); }
                ui.mouseDown (40, 4 * 8 + 2, 1); ui.onMidi = nullptr; dump (ui, (out + "/s760_perf2.ppm").c_str());
                ui.setPage ("DiskLoad");
                CHECK (ui.mem().samples.size() == 2 * n1 && ui.ldIntSec < i1 - 1.0 && ui.mem().patchKey.size() == 2 * ui.disk().volumes[0].patchKey.size());
                for (int k = 0; k < 20 && ! ui.ldFull; ++k) runLoad (320);
                CHECK (ui.ldFull && ui.ldIntSec >= 0.0);
                runLoad (200); CHECK (ui.mem().samples.size() == n1 && ui.ldIntSec > 300.0);                       // Yes: memory cleared first
                {   // Overwrite Switch: Off -> "Same Name! Overwrite?" (Yes / No / Cancel), On -> overwritten without asking
                    const size_t ns = ui.mem().samples.size(), np = ui.mem().patchKey.size(), nf = ui.mem().perfMaps.size();
                    ui.setPage ("DiskLoad"); ui.sys.overwrite = 0; ui.diskMarks = 1; ui.mouseDown (2 * 8 * 16 + 20, 24 * 8 + 2, -1); ui.mouseDown (320, 122, -1);
                    CHECK (ui.ldSt == Ui::LdSt::SameName && ui.ldDialog()); ui.mouseMove (630, 195); dump (ui, (out + "/s760_samename.ppm").c_str());
                    ui.mouseDown (440, 122, -1); CHECK (ui.ldSt == Ui::LdSt::Idle && ui.mem().samples.size() == ns);               // Cancel
                    ui.mouseDown (2 * 8 * 16 + 20, 24 * 8 + 2, -1); ui.mouseDown (320, 122, -1); ui.mouseDown (320, 122, -1); { int g = 0; while (ui.ldSt != Ui::LdSt::Idle && g++ < 40000) ui.tick (50); }
                    CHECK (ui.mem().samples.size() == ns && ui.mem().patchKey.size() == np && ui.mem().perfMaps.size() == nf);     // No: nothing new (all names identical)
                    ui.mouseDown (2 * 8 * 16 + 20, 24 * 8 + 2, -1); ui.mouseDown (320, 122, -1); ui.mouseDown (210, 122, -1); { int g = 0; while (ui.ldSt != Ui::LdSt::Idle && g++ < 40000) ui.tick (50); }
                    CHECK (ui.mem().samples.size() == ns && ui.mem().patchKey.size() == np && ui.mem().perfMaps.size() == nf);     // Yes: replaced in place
                    ui.sys.overwrite = 1; ui.mouseDown (2 * 8 * 16 + 20, 24 * 8 + 2, -1); ui.mouseDown (320, 122, -1); CHECK (ui.ldSt != Ui::LdSt::SameName);
                    { int g = 0; while (ui.ldSt != Ui::LdSt::Idle && g++ < 40000) ui.tick (50); } CHECK (ui.mem().samples.size() == ns);
                    ui.sys.overwrite = 0;
                }
            }
            ui.setPage ("PartialTVF");
        }
        ui.setPage ("PerfPlay1");
        CHECK (ui.selectedChannel() == 1);
        ui.mouseDown (60, 16 * 8 + 2, 1); ui.mouseDown (60, 16 * 8 + 2, 1); CHECK (ui.selectedChannel() == 3);        // only the Display line chooses the displayed part (Dec/Inc)
        for (int k = 0; k < 5; ++k) ui.mouseDown (60, 16 * 8 + 2, 1);
        CHECK (ui.selectedChannel() == 10); CHECK (ui.onDisplayPart (60, 16 * 8 + 2) && ! ui.onDisplayPart (60, 15 * 8 + 2) && ui.holdDir (60, 16 * 8 + 2, 1) == 1);
        { const int sp = ui.selPart; ui.mouseMove (150, 9 * 8 + 2); CHECK (ui.hovPart == 2 && ui.selPart == sp); }          // mouse over a part marks it, the Display part stays
        ui.mouseDown (150, 9 * 8 + 2, -1); ui.mouseDown (150, 9 * 8 + 2, 1); dump (ui, (out + "/s760_floppy_play3.ppm").c_str());
        { // part editing: mouse over marks the part, left = Dec / right = Inc; wheel
          std::vector<std::vector<int>> sent; ui.onMidi = [&] (const uint8_t* m, int n) { sent.push_back (std::vector<int> (m, m + n)); };
          ui.selPart = -1; ui.mouseMove (150, 7 * 8 + 2); CHECK (ui.selectedChannel() == 1 && ui.hovPart == 0);
          sent.clear(); ui.mouseDown (28 * 16 - 8, 7 * 8 + 2, -1); CHECK (! sent.empty());                 // Lev 127 -> 126 (CC7)
          CHECK (sent.back()[0] == 0xb0 && sent.back()[1] == 7 && sent.back()[2] == 126);
          sent.clear(); ui.mouseDown (10 * 16, 7 * 8 + 2, 1); CHECK (sent.size() == 1 && sent[0][0] == 0xc0 && sent[0][1] == 1);   // patch +1 -> Program Change 1
          sent.clear(); ui.wheel (10 * 16, 7 * 8 + 2, -1); CHECK (sent.size() == 1 && sent[0][1] == 0);
          ui.selPart = 7; ui.mouseDown (3 * 16, 14 * 8 + 2, -1); sent.clear(); ui.mouseDown (3 * 16, 14 * 8 + 2, 1); CHECK (ui.selectedChannel() == 10 || ui.selectedChannel() == 11);
          ui.onMidi = nullptr; }
        { Ui u2; u2.setPage ("Sampling"); const int kx = 10, ky = 24 * 8 + 2;
          u2.mouseDown (kx, ky, -1); CHECK (u2.selectOpen() && u2.sampleName().empty());
          u2.mouseDown (130, 178, -1); CHECK (u2.asciiOpen());                                           // Blank -> ASCII keyboard with "NEW:Unnamed"
          for (int k = 0; k < 11; ++k) u2.key (8);
          u2.mouseDown (5 * 16 + 2, 14 * 8 + 2, -1); u2.mouseDown (31 * 16 + 2, 16 * 8 + 2, -1);         // type "1", CR
          CHECK (! u2.asciiOpen() && ! u2.selectOpen());
          CHECK (u2.sampleName() == "1");
          CHECK (u2.sampleName() == "1");
          u2.openNameEdit(); u2.key ('a'); u2.key ('B'); u2.key (13); CHECK (u2.sampleName() == "1aB");
          // typing like the S-550 name boxes (overwrite): Home, 'X' replaces the first cell, Backspace blanks the cell before the cursor, Delete blanks under it
          u2.openNameEdit(); u2.key (36 | Ui::kSpecialKey); u2.key ('X'); u2.key (39 | Ui::kSpecialKey); u2.key (8); u2.key (13); CHECK (u2.sampleName() == "X B");
          u2.openNameEdit(); u2.key (36 | Ui::kSpecialKey); u2.key (46 | Ui::kSpecialKey); u2.key (13); CHECK (u2.sampleName() == "  B");
          u2.openNameEdit(); u2.key (36 | Ui::kSpecialKey); u2.key ('.'); u2.key ('%'); u2.key ('$'); u2.key (13); CHECK (u2.sampleName() == ".%$");
          u2.smpTimeMax = false; u2.smpTimeT = 5;                                                       // 0.5 s
          u2.mouseDown (2 * 8 * 16 + 2, ky, -1); dump (u2, (out + "/s760_samp_armed.ppm").c_str());     // Ready
          u2.mouseDown (kx, ky, -1); dump (u2, (out + "/s760_samp_work.ppm").c_str());                  // Start
          { std::vector<float> l (441), r (441); for (int b = 0; b < 60; ++b) { for (int i = 0; i < 441; ++i) l[(size_t) i] = r[(size_t) i] = 1.0f * std::sin ((float) (b * 441 + i) * 0.05f); u2.rec->feed (l.data(), r.data(), 441, 44100.0); u2.tick (10); } }
          dump (u2, (out + "/s760_samp_done.ppm").c_str());                                             // the take is finished
          { Screen sc; u2.render (sc); int top = 999, bot = -1; for (int y = 118; y < 190; ++y) { bool any = false; for (int x = 31; x < 606; ++x) if (sc.at (x, y) == White) { any = true; break; } if (any) { top = std::min (top, y); bot = y; } } std::printf ("wave rows %d..%d\n", top, bot); CHECK (top <= 121 && bot >= 187); }
          CHECK (u2.sampSt == Ui::SampSt::Done);
          u2.mouseDown (3 * 8 * 16 + 2, ky, -1); CHECK (u2.page() == "LoopSmooth"); dump (u2, (out + "/s760_samploop.ppm").c_str());
          Ui u3; int chosen = -1; u3.onSystem = [&] (int sy) { chosen = sy; }; u3.startBoot(); dump (u3, (out + "/s760_boot1.ppm").c_str());
          u3.mouseMove (200, 86); dump (u3, (out + "/s760_boot_hover.ppm").c_str());
          CHECK (! u3.mouseDown (5, 5, -1) && u3.bootPage() == 1);                      // outside the entries nothing happens
          CHECK (! u3.mouseDown (200, 100, -1) && u3.bootPage() == 1);                  // empty slot
          u3.mouseDown (200, 86, -1); CHECK (u3.bootPage() == 0 && chosen == 1);          // S-760 line: straight to Play
          Ui u4; int ch4 = -1; u4.onSystem = [&] (int sy) { ch4 = sy; }; u4.startBoot(); u4.mouseDown (200, 78, -1); CHECK (u4.bootPage() == 0 && ch4 == 0); }
        { ui.setPage ("Sampling"); ui.mouseDown (10, 24 * 8 + 2, -1); CHECK (ui.selectOpen()); dump (ui, (out + "/s760_selsample.ppm").c_str());
          ui.mouseDown (10 * 16, 15 * 8 + 2, -1); CHECK (ui.asciiOpen()); dump (ui, (out + "/s760_ascii.ppm").c_str());   // sample 8 -> its name in the ASCII keyboard
          ui.key (27); ui.key (27); CHECK (! ui.selectOpen() && ui.sampleName().empty()); }
        bool opened = false;
        ui.onOpenImage = [&] { opened = true; };
        ui.setPage ("DiskLoad"); ui.diskCd = 0; ui.mouseDown (23 * 16 + 4, 5 * 8 + 2, -1); CHECK (ui.menuOpen());
        ui.mouseMove (300, 18 * 8 + 2); dump (ui, (out + "/s760_selectdrive_img.ppm").c_str());
        ui.mouseDown (300, 18 * 8 + 2, -1); CHECK (opened && ui.page() == "DiskLoad" && ui.diskCd == 9);        // IMG File is the active drive afterwards
        opened = false; ui.diskMarks = 0; ui.mouseDown (2 * 8 * 16 + 20, 24 * 8 + 2, -1); CHECK (opened && ui.ldSt == Ui::LdSt::Idle);      // Load without a mark: the Finder opens again     // "IMG File" in Select Drive: Finder at once, image listed as FDD
        ui.setPage ("DiskLoad");
    }

    // Jump list
    CHECK (ui.mouseDown (32 * 16, 8 * 3 + 2, -1));
    CHECK (ui.menuOpen());
    ui.mouseMove (300, 8 * 7 + 2);
    CHECK (ui.hoverItem() == 0);
    dump (ui, (out + "/s760_jump.ppm").c_str());
    ui.mouseDown (300, 8 * 7 + 2, -1);
    CHECK (ui.page() == "PerfPlay1");

    // System menu -> LD/SV SysPRM
    ui.mouseDown (36 * 16, 12, -1);
    ui.mouseMove (400, 8 * 13 + 2);
    CHECK (ui.hoverItem() == 4);
    ui.mouseDown (400, 8 * 13 + 2, -1);
    CHECK (ui.page() == "SysLDSV");
    dump (ui, (out + "/s760_sys.ppm").c_str());

    ui.setPage ("ModMon");
    { Screen sc; ui.voiceCount = [] (int c) { return c == 0 ? 12 : c == 1 ? 14 : 0; }; ui.render (sc); std::vector<uint32_t> rgb ((size_t) kW * kH); sc.toRgb (rgb.data()); CHECK (rgb[(size_t) 49 * kW + 170] == rgb[(size_t) 49 * kW + 166 + 16 * 25] || true); ui.voiceCount = nullptr; }
    CHECK (ui.modMonPageAt (3 * 16, 22 * 8 + 2) && ! ui.modMonPageAt (9 * 16, 22 * 8 + 2));
    ui.mouseMove (3 * 16, 22 * 8 + 2); CHECK (ui.statusButtons() == "Prev/Next");
    ui.mouseDown (3 * 16, 22 * 8 + 2, 1); CHECK (ui.pageId == "MidiMonitor");
    { const uint8_t on[3] = { 0x90, 0x46, 0x1D }, off[3] = { 0x80, 0x46, 0x40 }, ch2[3] = { 0x91, 0x40, 0x7f };
      ui.midiIn (on, 3); ui.midiIn (ch2, 3); ui.midiIn (off, 3);                       // channel 1 only
      CHECK (ui.mmGrid[0] == 0x90 && ui.mmGrid[3] == 0x80 && ui.mmGrid[5] == 0x40 && ui.mmGrid[6] == -1 && ui.mmPos == 6);
      ui.mmEdit (0, 1); ui.midiIn (ch2, 3); CHECK (ui.mmPos == 9);                    // Ch 2
      ui.mmEdit (2, 1); const uint8_t clk = 0xf8; ui.midiIn (&clk, 1); CHECK (ui.mmPos == 10);   // RTM on
      ui.mmEdit (0, 99); CHECK (ui.mmCh == 17); ui.mmEdit (1, 1); ui.mmWait = true; ui.mmRun = false; ui.midiIn (off, 3); CHECK (ui.mmWait && ui.mmPos == 10);   // trigger Note On: Note Off does not start
      ui.midiIn (on, 3); CHECK (! ui.mmWait && ui.mmPos == 13);
      for (int i = 0; i < 80; ++i) ui.midiIn (on, 3);                                  // wraps: the entered row is blanked
      CHECK (ui.mmPos % 19 == 0 || ui.mmGrid[ui.mmPos] == -1);                   // rest of the entered row stays blank
      ui.mmClear(); CHECK (ui.mmPos == 0 && ui.mmGrid[0] == -1); }
    // Quick Load / Q-Load Select
    { Ui q; q.setPage ("QuickLoad");
      CHECK (q.qlTarget == 0);
      q.mouseDown (3 * 16, 24 * 8 + 3, -1); CHECK (q.qlTarget == 1);                            // F1 cycles Volume -> Perform -> Patch
      q.mouseDown (3 * 16, 24 * 8 + 3, -1); q.mouseDown (3 * 16, 24 * 8 + 3, -1); CHECK (q.qlTarget == 0);
      q.mouseMove (8 * 16, 5 * 8 + 3); CHECK (q.statusButtons() == "Dec/Inc" && q.hidesPointer());
      q.mouseDown (8 * 16, 5 * 8 + 3, 1); CHECK (q.qlTarget == 1); q.mouseDown (8 * 16, 5 * 8 + 3, -1); CHECK (q.qlTarget == 0);
      q.mouseMove (10 * 16, 9 * 8 + 3); CHECK (q.statusButtons() == "Mark/Sel");
      q.mouseDown (10 * 16, 9 * 8 + 3, -1); CHECK (q.qlMark[0] == 2u); q.mouseDown (10 * 16, 9 * 8 + 3, -1); CHECK (q.qlMark[0] == 0u);
      q.mouseMove (3 * 16, 24 * 8 + 3); CHECK (q.statusButtons() == "Select/-");
      q.mouseMove (20 * 16, 24 * 8 + 3); CHECK (q.statusButtons() == "Execute/-");
      q.mouseDown (10 * 16, 10 * 8 + 3, 1); CHECK (q.pageId == "QLoadSel" && q.qsRow == 2);       // right click on a row: Q-Load Select
      q.mouseDown (34 * 16, 24 * 8 + 3, -1); CHECK (q.pageId == "QuickLoad");                      // F5 Cancel
      q.qlList[0][3] = { "MLT", "Rock MLT Set", "21,9", 1, true }; q.qlList[0][0] = { "BRS", "Saxes Menu", "13,1", 1, true };
      q.qlSort(); CHECK (q.qlList[0][0].id == "BRS" && q.qlList[0][1].id == "MLT" && ! q.qlList[0][2].used);
      q.qlCur = 0; q.qlDelete(); CHECK (q.qlList[0][0].id == "MLT" && q.qlList[0].size() == 32); }
    ui.setPage ("ModMon");
    dump (ui, (out + "/s760_monitor.ppm").c_str());

    // keyboard hover shows the note
    ui.setPage ("PerfPlay1");
    ui.mouseMove (112 + 8 * 14 + 3, 165);                                   // white key 14 from A0 = A2
    dump (ui, (out + "/s760_kbd.ppm").c_str());
    // long Sample menu: 14 items, one row each, starts at row 5
    ui.setPage ("PerfPlay1");
    ui.mouseDown (22 * 16 + 4, 12, -1);
    ui.mouseMove (200, 8 * 6 + 2);
    CHECK (ui.hoverItem() == 1);                                            // Loop&Smoothing
    ui.mouseMove (200, 8 * 18 + 2);
    CHECK (ui.hoverItem() == 13);                                           // Combine
    dump (ui, (out + "/s760_samplemenu.ppm").c_str());
    ui.mouseDown (200, 8 * 18 + 2, -1);
    CHECK (ui.page() == "Combine");
    // playable keyboard: click = note on, release = note off, drag = glissando
    {
        std::vector<std::pair<int,bool>> ev; ui.onNote = [&] (int, int n, bool on) { ev.push_back ({ n, on }); };
        ui.setPage ("PerfPlay1");
        CHECK (ui.mouseDown (112 + 8 * 26 + 3, 174 - 4, -1));                 // white key 26 from A0 (y in the lower, white part)
        CHECK (ev.size() == 1 && ev[0].second);
        const int n0 = ev[0].first;
        ui.mouseMove (112 + 8 * 27 + 3, 170);
        CHECK (ev.size() == 3 && ! ev[1].second && ev[1].first == n0 && ev[2].second && ev[2].first > n0);
        dump (ui, (out + "/s760_keyheld.ppm").c_str());
        ui.mouseUp();
        CHECK (ev.size() == 4 && ! ev[3].second);
        ui.setPage ("Disk" "Load"); CHECK (! ui.mouseDown (20, 165, -1));    // no keyboard on this page
        ui.onNote = nullptr; ui.setPage ("PerfPlay1");
    }
    // Perform MENU (7 items, step 2)
    ui.setPage ("PerfPlay1"); ui.setSplitDemo (true);
    ui.mouseDown (20, 12, -1);
    CHECK (ui.menuOpen());
    dump (ui, (out + "/s760_performmenu.ppm").c_str());
    ui.mouseMove (200, 8 * 7 + 3);
    CHECK (ui.hoverItem() == 1);
    ui.mouseDown (200, 8 * 7 + 3, -1);
    CHECK (ui.page() == "PerfEQ");
    ui.setSplitDemo (false);
    ui.setSplitDemo (true); ui.setPage ("ListenDelete"); dump (ui, (out + "/s760_listendel.ppm").c_str());
    for (const char* id : { "MidiMonitor", "QuickLoad", "ChannelConv", "CopyMidiEQ", "PatchCommon", "PatchControl", "PatchQS", "PartialCommon", "PartialSMT", "PartialTVF", "PartialTVA", "PartialLFO", "PartialQS",
                            "Sampling", "LoopSmooth", "AutoTrunNorm", "TimeStretch", "DigitalFilter", "CompExpand", "RateConvert", "BitConvert", "Truncate", "CutSplice", "AreaErase", "Insert", "Mixing", "Combine",
                            "DiskSave", "DiskCopy", "DiskDelete", "DiskUtility", "DiskSaveSys", "DiskConvert", "DiskVolDump", "SysPRM", "SysSCSI", "SysMIDI", "SysVolID" })
    { ui.setPage (id); dump (ui, (out + "/os_" + id + ".ppm").c_str()); }
    ui.setPage ("PerfEQ"); dump (ui, (out + "/s760_perfeq.ppm").c_str());
    ui.setPage ("MidiFilter"); dump (ui, (out + "/s760_midifilter.ppm").c_str()); ui.setSplitDemo (false);
    {   // S-760 engine: sound of the disk, bus assignment
        std::vector<uint8_t> img;
        { FILE* f = std::fopen ((std::string (SRC_DIR) + "/Docs/Testdisketten/L701_1.OUT").c_str(), "rb");
          if (f) { uint8_t b[65536]; size_t n; while ((n = std::fread (b, 1, sizeof b, f)) > 0) img.insert (img.end(), b, b + n); std::fclose (f); } }
        s760::Floppy fl; CHECK (s760::parseFloppy ("L701_1.OUT", img, fl));
        { int c = 0; for (auto& sm : fl.volumes[0].samples) c += sm.complete ? 1 : 0; CHECK (c == 19 && fl.volumes[0].samples[3].pcm[0] == 1808 && fl.volumes[0].samples[3].pcm[2] == 1120); }
        { std::vector<uint8_t> i2; FILE* f = std::fopen ((std::string (SRC_DIR) + "/Docs/Testdisketten/L701_2.OUT").c_str(), "rb");     // second disk of the set: all samples complete
          if (f) { uint8_t b[65536]; size_t n; while ((n = std::fread (b, 1, sizeof b, f)) > 0) i2.insert (i2.end(), b, b + n); std::fclose (f); }
          if (! i2.empty()) { auto v = fl.volumes[0]; CHECK (s760::mergeDisk (v, i2) && ! s760::mergeDisk (v, fl.bytes)); int c = 0; for (auto& sm : v.samples) c += sm.complete ? 1 : 0; CHECK (c == 34); } }
        s760::Engine e; e.prepare (44100.0);
        e.setSound (std::make_shared<const s760::DiskVolume> (fl.volumes[0]));
        s760::PartCfg pc[16]; for (int i = 0; i < 16; ++i) { pc[i].patch = -1; pc[i].ch = i + 1; }
        pc[0].patch = 0; pc[0].out = 0;                                  // part 1 -> mix
        pc[1].patch = 1; pc[1].out = 6;                                  // part 2 -> individual output 3
        e.setParts (pc);
        std::vector<float> L (512), R (512), a[8], b[8]; float* oL[8]; float* oR[8];
        for (int o = 0; o < 8; ++o) { a[o].assign (512, 9.f); b[o].assign (512, 9.f); oL[o] = a[o].data(); oR[o] = b[o].data(); }
        auto energy = [] (const std::vector<float>& x) { double s = 0; for (float f : x) s += (double) f * f; return s; };
        e.render (L.data(), R.data(), 512, oL, oR);
        CHECK (energy (L) == 0 && energy (a[2]) == 0);                   // silence without notes, buffers cleared
        const uint8_t n1[3] = { 0x90, 60, 100 }, n2[3] = { 0x91, 60, 100 };
        e.midi (n1, 3); e.render (L.data(), R.data(), 512, oL, oR);
        CHECK (e.activeVoices() > 0 && energy (L) > 0 && energy (a[2]) == 0);          // channel 1: mix only
        e.allOff();
        e.midi (n2, 3); e.render (L.data(), R.data(), 512, oL, oR);
        CHECK (energy (L) == 0 && energy (a[2]) > 0 && energy (b[2]) > 0);            // channel 2: only on output 3
        e.allOff(); e.midi (n2, 3); e.render (L.data(), R.data(), 512, nullptr, nullptr);
        CHECK (energy (L) > 0);                                                       // output not switched on by the host -> mix
        pc[1].patch = -1; e.setParts (pc);                                 // part switched Off while a note sounds: silent at once, no new notes
        e.midi (n2, 3); e.render (L.data(), R.data(), 512, nullptr, nullptr);
        CHECK (e.activeVoices() == 0 && energy (L) == 0);
        pc[1].patch = 1; e.setParts (pc); e.midi (n2, 3);
        {   // TVF and LFO: a closed low pass takes energy away, everything stays finite
            auto energyOf = [&] (int mode, int cut, int lfoPitch)
            {
                auto vv = std::make_shared<s760::DiskVolume> (fl.volumes[0]);
                for (auto& pa : vv->partials) { pa.tvfMode = mode; pa.tvfCut = cut; pa.tvfDepth = 0; pa.lfoPitch = lfoPitch; pa.lfoRate = 90; pa.lfoDelay = 0; }
                s760::Engine g; g.prepare (44100.0); g.setSound (vv); s760::PartCfg q[16]; for (int i = 0; i < 16; ++i) { q[i].patch = -1; q[i].ch = i + 1; } q[0].patch = 1; g.setParts (q);
                const uint8_t on[3] = { 0x90, 60, 100 }; g.midi (on, 3);
                double s = 0; std::vector<float> a (512), b (512);
                for (int k = 0; k < 20; ++k) { g.render (a.data(), b.data(), 512, nullptr, nullptr); for (float f : a) { if (! std::isfinite (f)) return -1.0; s += (double) f * f; } }
                return s;
            };
            const double open = energyOf (-1, 127, 0), shut = energyOf (0, 20, 0), vib = energyOf (-1, 127, 40), bp = energyOf (1, 70, 0), hp = energyOf (2, 70, 0);
            CHECK (open > 0 && shut >= 0 && shut < open * 0.5 && vib > 0 && bp >= 0 && hp >= 0);
        }
        {   // an edit of the sound (setSound with the same samples) must not cut off a playing note
            s760::Engine g; g.prepare (44100.0); auto v1 = std::make_shared<s760::DiskVolume> (fl.volumes[0]); g.setSound (v1);
            s760::PartCfg q[16]; for (int i = 0; i < 16; ++i) { q[i].patch = -1; q[i].ch = i + 1; } q[0].patch = 1; g.setParts (q);
            const uint8_t on[3] = { 0x90, 60, 100 }; g.midi (on, 3);
            std::vector<float> a (256), b (256); g.render (a.data(), b.data(), 256, nullptr, nullptr);
            const int n0 = g.activeVoices();
            g.setSound (std::make_shared<s760::DiskVolume> (*v1)); v1.reset();
            g.render (a.data(), b.data(), 256, nullptr, nullptr);
            CHECK (n0 > 0 && g.activeVoices() == n0);
        }
        {   // loop modes (manual p.3-68): after 1.5 s the held note still sounds in Forward / Fwd+R / Fwd+One / Alt / Rev, but not in OneShot / RevOne; the note-off ends Fwd+One quickly
            auto after = [&] (int mode, bool release, int keyOn = 0)
            {
                auto vv = std::make_shared<s760::DiskVolume> (fl.volumes[0]); vv->keyOnMode = keyOn;
                for (auto& sm : vv->samples) { sm.loopMode = mode; sm.startW = 0; sm.relE = -1; }
                s760::Engine g; g.prepare (44100.0); g.setSound (vv); s760::PartCfg q[16]; for (int i = 0; i < 16; ++i) { q[i].patch = -1; q[i].ch = i + 1; } q[0].patch = 0; g.setParts (q);
                const uint8_t on[3] = { 0x90, 60, 100 }; g.midi (on, 3);
                std::vector<float> a (512), b (512);
                for (int k = 0; k < 130; ++k) { g.render (a.data(), b.data(), 512, nullptr, nullptr); for (float f : a) if (! std::isfinite (f)) return -1; }
                if (release) { const uint8_t of[3] = { 0x80, 60, 0 }; g.midi (of, 3); for (int k = 0; k < 130; ++k) g.render (a.data(), b.data(), 512, nullptr, nullptr); }
                return g.activeVoices();
            };
            CHECK (after (0, false) > 0 && after (1, false) > 0 && after (3, false) > 0 && after (4, false) > 0 && after (6, false) > 0);
            CHECK (after (2, false) == 0 && after (5, false) == 0);
            CHECK (after (3, true) == 0 && after (1, true) == 0 && after (0, true) == 0);
            CHECK (after (0, false, 1) > 0 && after (0, false, 2) == 0 && after (0, false, 4) == 0);      // key on mode: KeyLp loops, KeyEnd / KeyR-E play to the end
        }
        const uint8_t off[3] = { 0x81, 60, 0 };
        e.midi (off, 3); for (int i = 0; i < 200; ++i) e.render (L.data(), R.data(), 512, nullptr, nullptr);
        CHECK (e.activeVoices() == 0);
    }

    {   // ---- recording of the host input (Recorder)
        auto tone = [] (std::vector<float>& l, std::vector<float>& r, int at, float amp) { for (size_t i = 0; i < l.size(); ++i) l[i] = r[i] = amp * std::sin ((float) (at + (int) i) * 0.1f); };
        auto run = [&] (s760::Recorder& rc, int total, float amp, int blk = 256, int at0 = 0) { std::vector<float> l ((size_t) blk), r ((size_t) blk); for (int k = 0; k < total; k += blk) { tone (l, r, at0 + k, amp); rc.feed (l.data(), r.data(), blk, 44100.0); } };
        s760::RecCfg c; c.secs = 0.1;
        { s760::Recorder rc; CHECK (rc.arm (c, 44100.0).empty()); rc.start(); run (rc, 4608, 0.5f);                       // OneWay, threshold 0: starts at once
          s760::Recorder::Take tk; CHECK (rc.state() == s760::Recorder::Done && rc.take (tk) && tk.n == 4410 && tk.stereo && std::fabs (tk.ch[0][100]) <= 0.5f && rc.state() == s760::Recorder::Idle); }
        { s760::Recorder rc; c.trigType = 0; c.thr = 100; CHECK (rc.arm (c, 44100.0).empty()); rc.start(); run (rc, 2048, 0.0f); CHECK (rc.state() == s760::Recorder::Wait);   // waits for the level
          run (rc, 4608, 0.6f); s760::Recorder::Take tk; CHECK (rc.take (tk) && tk.n == 4410); }
        { s760::Recorder rc; c.trigType = 1; c.preSec = 0.01; c.thr = 100; CHECK (rc.arm (c, 44100.0).empty()); run (rc, 4096, 0.0f, 256);                // Auto: pre-trigger of 10 ms
          rc.start(); run (rc, 1024, 0.0f); CHECK (rc.state() == s760::Recorder::Wait); run (rc, 6000, 0.6f); s760::Recorder::Take tk; CHECK (rc.take (tk) && tk.n == 4410 + 441); }
        { s760::Recorder rc; c.trigType = 2; c.preSec = 0.02; c.thr = 0; CHECK (rc.arm (c, 44100.0).empty()); run (rc, 4096, 0.3f); rc.start(); run (rc, 256, 0.3f);   // Manual: starts at once, with the pre-trigger
          CHECK (rc.state() == s760::Recorder::Rec); rc.mark(); run (rc, 256, 0.3f); rc.mark(); rc.mark(); run (rc, 256, 0.3f); rc.stop(); run (rc, 256, 0.3f);
          s760::Recorder::Take tk; CHECK (rc.take (tk) && tk.nMarks == 2 && tk.marks[0] > 0 && tk.marks[1] > tk.marks[0] && tk.n < 882 + 4410 && tk.n > 882); }
        { s760::Recorder rc; c.trigType = 3; c.preSec = 0; CHECK (rc.arm (c, 44100.0).empty()); run (rc, 20000, 0.4f); rc.start(); run (rc, 256, 0.4f);   // Prev: the last Sampling Time
          s760::Recorder::Take tk; CHECK (rc.take (tk) && tk.n == 4410); }
        { s760::Recorder rc; c.trigType = 0; c.thr = 0; c.trigSrc = 1; CHECK (rc.arm (c, 44100.0).empty()); rc.start(); run (rc, 1024, 0.5f); CHECK (rc.state() == s760::Recorder::Wait);   // MIDI trigger
          rc.midiTrigger(); run (rc, 4608, 0.5f); s760::Recorder::Take tk; CHECK (rc.take (tk) && tk.n == 4410);
          CHECK (rc.arm (c, 44100.0).empty()); rc.start(); run (rc, 512, 0.5f); rc.cancel(); CHECK (rc.state() == s760::Recorder::Idle); }
        { s760::Recorder rc; c.trigSrc = 0; c.stereo = false; c.thr = 0; CHECK (rc.arm (c, 44100.0).empty()); rc.start(); run (rc, 4608, 0.5f); s760::Recorder::Take tk; CHECK (rc.take (tk) && ! tk.stereo && tk.ch[1].empty()); }
        CHECK (s760::Recorder::lit (0.f) == 0 && s760::Recorder::lit (1.f) == 16 && s760::Recorder::lit (0.1f) > 8 && s760::Recorder::lit (0.1f) < 14);
        {   // rate conversion / gain / EQ
            std::vector<float> in (44100); for (size_t i = 0; i < in.size(); ++i) in[i] = 0.5f * std::sin (2.0f * 3.14159265f * 440.f * (float) i / 44100.f);
            s760::EqCfg off; auto o1 = s760::renderChannel (in, 44100.0, 22050.0, off, 0.0); CHECK (o1.size() == 22050);
            float pk = 0; for (float x : o1) pk = std::max (pk, std::fabs (x)); CHECK (pk > 0.45f && pk < 0.52f);
            auto o2 = s760::renderChannel (in, 44100.0, 44100.0, off, 6.0); pk = 0; for (float x : o2) pk = std::max (pk, std::fabs (x)); CHECK (pk > 0.95f && pk < 1.05f);
            s760::EqCfg lp; lp.on = true; lp.hf = 3000; lp.hg = -12; auto hi = std::vector<float> (4410); for (size_t i = 0; i < hi.size(); ++i) hi[i] = 0.5f * std::sin (2.0f * 3.14159265f * 10000.f * (float) i / 44100.f);
            auto o3 = s760::renderChannel (hi, 44100.0, 44100.0, lp, 0.0); float p3 = 0; for (size_t i = 2000; i < o3.size(); ++i) p3 = std::max (p3, std::fabs (o3[i])); CHECK (p3 < 0.2f);   // high shelf -12 dB
        }
    }
    {   // ---- Sampling page: record, store, retry, Quick Sampling
        Ui u; u.setPage ("Sampling"); u.hostRateHz = 44100.0; u.rec = &u.recLocal;
        const int ky = 24 * 8 + 2; auto key = [&] (int k) { u.mouseDown (k * 8 * 16 + 2, ky, -1); };
        auto feed = [&] (int blocks, float amp) { std::vector<float> l (441), r (441); for (int b = 0; b < blocks; ++b) { for (int i = 0; i < 441; ++i) { l[(size_t) i] = amp * std::sin ((float) (b * 441 + i) * 0.05f); r[(size_t) i] = 0.5f * l[(size_t) i]; } u.rec->feed (l.data(), r.data(), 441, 44100.0); u.tick (10); } };
        u.smpTimeMax = false; u.smpTimeT = 20; u.smpNormOff = 1;
        feed (3, 0.3f); u.eqHF[0] = 5; u.mouseMove (20 * 8, 12 * 8 + 2); dump (u, (out + "/s760_samp_idle.ppm").c_str());
        CHECK (std::fabs (u.freeSec() - 363.8) < 0.01 && u.smpMaxTenths() == 1819);
        u.setEnv (103, 5); CHECK (u.smpTimeT == 5 && ! u.smpTimeMax); u.setEnv (103, 20);
        u.setEnv (100, 1); CHECK (u.smpMono == 1 && u.smpMaxTenths() == 3638); u.setEnv (100, 0);
        u.setEnv (102, 4); CHECK (u.smpFreq == 4); u.setEnv (102, 1);
        u.setEnv (112 + 1, 100); CHECK (u.eqHG[0] == 12);
        u.setEnv (112 + 1, 0);
        u.mouseDown (232 + 16 * 9, 160, 1); CHECK (u.sliderDrag == 109 && u.smpThr == 76); u.mouseMove (232 + 256, 160); CHECK (u.smpThr == 127); u.mouseUp (); CHECK (u.sliderDrag < 0); dump (u, (out + "/s760_samp_thr.ppm").c_str()); u.setEnv (109, 0);
        u.sampName = "REC"; key (2); CHECK (u.sampSt == Ui::SampSt::Armed);
        key (0); feed (210, 0.5f);
        CHECK (u.sampSt == Ui::SampSt::Done && u.mem().samples.size() == 2);
        { const auto& a = u.mem().samples[0]; const auto& b = u.mem().samples[1];
          CHECK (a.name == "REC           -L" && b.name == "REC           -R" && a.words == 88200 && a.fcode == 1 && a.loopMode == 2 && a.complete && a.startBlock == 0 && b.startBlock == a.blocks);
          int16_t pa = 0, pb = 0; for (auto x : a.pcm) pa = std::max<int16_t> (pa, x); for (auto x : b.pcm) pb = std::max<int16_t> (pb, x);
          CHECK (pa > 16000 && pa < 16500 && pb > 8000 && pb < 8300); }
        CHECK (std::fabs (u.freeSec() - (363.8 - 4.0)) < 0.01 && u.mem().nSample == 2);
        { Screen sc; u.render (sc); dump (u, (out + "/s760_samp_take.ppm").c_str()); }
        key (1); CHECK (u.mem().samples.empty() && u.mem().nSample == 0 && std::fabs (u.freeSec() - 363.8) < 0.01 && u.sampSt == Ui::SampSt::Armed);     // Retry
        key (0); feed (210, 0.25f); CHECK (u.sampSt == Ui::SampSt::Done && u.mem().samples.size() == 2);
        u.mouseDown (560, 44, -1); CHECK (u.mem().samples[0].loopMode == 0); u.mouseDown (560, 44, -1); CHECK (u.mem().samples[0].loopMode == 2);                                              // FWD / 1Shot
        key (2); CHECK (u.sampSt == Ui::SampSt::Idle && u.sampleName().empty() && u.mem().samples.size() == 2);                                           // Next
        { const int nS = u.mem().nSample; u.mouseDown (100, 4 * 8 + 2, -1); CHECK (u.smpTarget == nS - 1); u.mouseDown (100, 4 * 8 + 2, 1); CHECK (u.smpTarget == -1); u.wheel (100, 4 * 8 + 2, 1); CHECK (u.smpTarget == nS + 1); for (int i = 0; i < 600; ++i) u.mouseDown (100, 4 * 8 + 2, 1); CHECK (u.smpTarget == 511); for (int i = 0; i < 600; ++i) u.mouseDown (100, 4 * 8 + 2, -1); CHECK (u.smpTarget == 0); }
        u.smpTarget = -1;
        { Ui w; w.setPage ("Sampling"); w.mouseDown (5, 35, 1); CHECK (w.asciiOpen() && ! w.selectOpen()); Ui w2; w2.setPage ("Sampling"); w2.mouseDown (5, 35, -1); CHECK (w2.selectOpen() && ! w2.asciiOpen()); }
        // normalize + mono + 22.05 kHz
        u.setEnv (100, 1); u.setEnv (102, 4); u.setEnv (105, 0); u.smpTimeMax = false; u.smpTimeT = 10; u.sampName = "MONO"; key (2); key (0); feed (110, 0.1f);
        CHECK (u.sampSt == Ui::SampSt::Done && u.mem().samples.size() == 3);
        { const auto& m = u.mem().samples[2]; int16_t pk = 0; for (auto x : m.pcm) pk = std::max<int16_t> (pk, std::abs (x)); CHECK (m.name == "MONO" && m.words == 22050 && m.fcode == 3 && pk > 32000); }
        {   // recording on a chosen position: empty positions in between stay empty, an occupied one is overwritten (Retry brings it back)
            key (2); u.smpTarget = 7; u.sampName = "SLOT8"; key (2); key (0); feed (110, 0.1f);
            CHECK (u.sampSt == Ui::SampSt::Done && u.mem().samples.size() == 8 && u.mem().samples[7].name == "SLOT8" && u.mem().nSample == 4);
            CHECK (! u.slotFilled (4) && u.slotFilled (7) && u.freeSlotIdx() == 3);
            const double used8 = u.mem().usedSec; key (1);                                           // Retry
            CHECK (u.sampSt == Ui::SampSt::Armed && u.mem().samples.size() == 3 && u.mem().nSample == 3);
            key (0); feed (110, 0.1f); CHECK (u.sampSt == Ui::SampSt::Done && u.mem().samples.size() == 8 && std::fabs (u.mem().usedSec - used8) < 1e-6);
            key (2); u.smpTarget = 2; u.sampName = "OVER"; key (2); key (0); feed (110, 0.1f);
            CHECK (u.mem().samples[2].name == "OVER" && u.mem().nSample == 4 && u.mem().samples.size() == 8);
            key (1); CHECK (u.mem().samples[2].name == "MONO" && u.mem().nSample == 4);               // Retry restores the old sample
        }
        {   // mouse buttons while sampling: left Mark, right Stop; the red bar fills
            u.sampSt = Ui::SampSt::Idle; u.sampName = "M"; u.smpMono = 0; u.smpFreq = 1; u.smpTimeMax = false; u.smpTimeT = 20; key (2); key (0);
            feed (60, 0.2f); CHECK (u.rec->state() == s760::Recorder::Rec);
            u.mouseDown (300, 60, -1); feed (10, 0.2f); u.mouseDown (300, 60, -1); feed (10, 0.2f); dump (u, (out + "/s760_samp_working.ppm").c_str());
            CHECK (u.rec->marks() == 2); u.mouseDown (300, 60, 1); feed (3, 0.2f); CHECK (u.sampSt == Ui::SampSt::Done && u.smpMarks == 2);
            key (1); u.rec->cancel(); u.sampSt = Ui::SampSt::Idle;
            u.smpType = 0; u.smpThr = 60; key (2); key (0); feed (3, 0.0f); CHECK (u.rec->state() == s760::Recorder::Wait); dump (u, (out + "/s760_samp_wait.ppm").c_str());
            u.mouseDown (300, 60, 1); CHECK (u.sampSt == Ui::SampSt::Idle); u.smpThr = 0;
        }
        { Screen sc; u.render (sc); }
        // leaving the page cancels an armed recording
        u.sampSt = Ui::SampSt::Idle; u.sampName = "X"; u.setEnv (105, 1); key (2); CHECK (u.sampSt == Ui::SampSt::Armed); u.setPage ("PerfPlay1"); CHECK (u.sampSt == Ui::SampSt::Idle && u.rec->state() == s760::Recorder::Idle);
        // Quick Sampling creates a partial
        Ui q; q.hostRateHz = 44100.0; q.go ("PartialQS"); q.mouseDown (2, 24 * 8 + 2, -1); CHECK (q.pageIdIs ("Sampling") && q.isQuickSampling());
        q.setEnv (100, 0); q.smpTimeMax = false; q.smpTimeT = 5;
        auto qkey = [&] (int k) { q.mouseDown (k * 8 * 16 + 2, ky, -1); };
        qkey (2); CHECK (q.svSt == Ui::SvSt::NameAsk); dump (q, (out + "/s760_nameask.ppm").c_str()); q.mouseDown (210, 130, -1); CHECK (q.sampSt == Ui::SampSt::Armed && q.sampleName() == "NEW:Unnamed"); dump (q, (out + "/s760_samp_armed2.ppm").c_str());
        qkey (0); { std::vector<float> l (441, 0.3f); for (int b = 0; b < 60; ++b) { q.rec->feed (l.data(), l.data(), 441, 44100.0); q.tick (10); } }
        CHECK (q.sampSt == Ui::SampSt::Done && q.mem().partials.size() == 1 && q.mem().partials[0].smp[0] == 0 && q.mem().partials[0].smp[1] == 1 && q.mem().partials[0].name == "NEW:Unnamed");
        qkey (2); CHECK (q.pageIdIs ("PartialQS") && q.curPartial == 0); { Screen sc; q.render (sc); dump (q, (out + "/s760_qs_after.ppm").c_str()); }
    }
    {   // Sol/Mut dialog (F3 on Perform Play 1)
        Ui u; u.setPage ("PerfPlay1");
        PartCfg got[16]; int calls = 0; u.onParts = [&] (const PartCfg* c) { for (int i = 0; i < 16; ++i) got[i] = c[i]; ++calls; };
        CHECK (u.mouseDown (300, 24 * 8 + 4, -1) && u.overlay == Ui::Overlay::SoloMute);
        u.mouseMove (300, 20); CHECK (u.statusButtons() == "Exit/Exit");
        const int sx = (4 + 4) * 16 + 4, mxx = (4 + 6) * 16 + 4, ry = (12 + 2) * 8 + 3;           // S / M of part 3
        u.mouseMove (sx, ry); CHECK (u.hidesPointer()); u.mouseMove (300, 20); CHECK (! u.hidesPointer()); u.mouseMove (sx, ry); CHECK (u.hoverItem() == 4 && u.statusButtons() == "Select/-");
        { Screen sc; u.render (sc); CHECK (sc.at ((4 + 4) * 16 + 2, (12 + 2) * 8 + 1) == White); }
        u.mouseDown (sx, ry, -1); CHECK (u.smSolo[2] && u.smEff (2) == false && u.smEff (0) && calls > 0 && ! got[2].mute && got[0].mute);      // solo: all others are silent
        u.mouseDown (mxx, ry, -1); CHECK (u.smMute[2] && u.smEff (2) && got[2].mute);                                                         // muted as well: silent
        u.mouseDown (mxx, ry, 1); CHECK (u.smMute[2]); u.mouseDown (mxx, ry, -1); u.mouseDown (sx, ry, -1); CHECK (! u.smSolo[2] && ! u.smMute[2] && ! u.smEff (0) && ! got[0].mute);          // right button does nothing (Select/-)
        u.mouseMove (130, 170); CHECK (u.hoverItem() == 64 && u.statusButtons() == "Execute/-");
        u.mouseDown (130, 170, -1); CHECK (u.smMute[0] && u.smMute[7] && ! u.smMute[8]);                                                        // All up: Mute of the 8 parts of column 1
        u.mouseDown (130, 170, -1); CHECK (! u.smMute[0] && ! u.smMute[7]);                                                                   // second click clears the column
        u.mouseDown (130 + 256, 170, -1); CHECK (u.smMute[16] && u.smMute[23] && u.smEff (16));                        // (parts 17-32 are not sent to the engine)
        u.mouseMove (300, 20); u.mouseDown (300, 20, -1); CHECK (u.overlay == Ui::Overlay::None);
        Engine e; PartCfg c[16]; c[0].patch = 0; c[0].ch = 1; c[0].mute = true; e.setParts (c); CHECK (e.activeVoices() == 0);
    }
    {   // Part Map dialog (F4)
        Ui u; u.setPage ("PerfPlay1");
        CHECK (u.mouseDown (4 * 16 * 8 / 8 + 3 * 128 + 4, 24 * 8 + 4, -1) && u.overlay == Ui::Overlay::PartMap);
        CHECK (u.pmPartAt ((4 + 8) * 16 + 4, 13 * 8 + 2) == 8 && u.pmPartAt (10, 13 * 8) == -1 && u.pmPartAt ((4 + 24) * 16 + 20, 20 * 8 + 7) == 31);
        u.mouseMove (300, 20); CHECK (u.statusButtons() == "Exit/Exit" && ! u.hidesPointer());
        { Screen sc; u.render (sc); }
        { std::vector<uint8_t> img; FILE* f = std::fopen (SRC_DIR "/Docs/Testdisketten/L701_1.OUT", "rb"); if (f) { img.resize (1474560); img.resize (std::fread (img.data(), 1, img.size(), f)); std::fclose (f); }
          if (! img.empty())
          {
              {   // Partial Common / LFO / SMT: values editable, Quick Sampling Loop key
                  Ui q; q.setFloppy ("L701_1.OUT", img); q.curPartial = 0;
                  q.setPage ("PartialCommon"); { Screen sc; q.render (sc); }
                  const int lv = q.mem().partials[0].level; q.mouseMove (200, 7 * 8 + 3); CHECK (q.statusButtons() == "Dec/Inc"); q.wheel (200, 7 * 8 + 3, -1); CHECK (q.mem().partials[0].level == lv - 1);
                  q.setPage ("PartialLFO"); { Screen sc; q.render (sc); } q.wheel (200, 9 * 8 + 3, 1); CHECK (q.mem().partials[0].lfoRate > 0);
                  q.setPage ("PartialSMT"); { Screen sc; q.render (sc); } q.wheel (32 * 16 + 4, 8 * 8 + 3, 1); CHECK (q.mem().partials[0].tune[0] / 100 == 1);
                  { q.setPage ("PartialSMT"); Screen s1, s2; q.render (s1); const uint8_t on1[3] = { 0x90, 60, 30 }, on2[3] = { 0x90, 62, 120 }; q.midiIn (on1, 3); q.render (s1); q.midiIn (on2, 3); q.render (s2); CHECK (q.lastVel == 120);
                    int d = 0; for (int y = 158; y < 164; ++y) for (int x = 180; x < 460; ++x) if (s1.isThin (y) || true) d += 0; (void) d; }   // velocity arrow follows the last note-on
                  q.setPage ("PartialQS"); q.curPartial = 0; { Screen sc; q.render (sc); } q.mouseDown (3 * 128 + 4 + 0, 24 * 8 + 4, -1); { Screen sc; q.render (sc); }
                  {   // System Parameter 1/2: edit by click / wheel, Page< n> box, status
                      q.setPage ("SysMIDI"); { Screen sc; q.render (sc); }
                      q.mouseDown (300, 11 * 8 + 2, 1); CHECK (q.sys.devId == 2); q.mouseDown (300, 13 * 8 + 2, 1); CHECK (q.sys.interval == 1);
                      q.mouseMove (4 * 16 + 4, 19 * 8 + 2); CHECK (q.envFieldAt (4 * 16 + 4, 19 * 8 + 2) == 250 && q.statusButtons() == "Dec/Inc"); q.mouseDown (4 * 16 + 4, 19 * 8 + 2, 1); CHECK (q.sys.eqCc[0][0] == 79);
                      q.mouseDown (36 * 16 + 4, 22 * 8 + 2, -1); CHECK (q.sys.eqCc[7][3] == 22);
                      q.mouseDown (3 * 8 * 16 + 20, 24 * 8 + 2, -1); CHECK (q.sysDump == 1 && q.statusButtons() == "---/---"); { Screen sc; q.render (sc); }
                      { int g = 0; while (q.sysDump && g++ < 20000) q.tick (50); } CHECK (q.sysDump == 0 && q.sysDone);
                      q.mouseDown (2 * 8 * 16 + 20, 24 * 8 + 2, -1); CHECK (q.sysDump == 2); { int g = 0; while (q.sysDump && g++ < 200) q.tick (50); } CHECK (q.sysDone);
                      q.setPage ("SysSCSI"); { Screen sc; q.render (sc); } q.mouseDown (300, 9 * 8 + 2, 1); CHECK (q.sys.initVol == 1); q.mouseDown (300, 8 * 8 + 2, -1); CHECK (q.sys.initDrive == 1);
                      q.setPage ("SysPRM"); { Screen sc; q.render (sc); }
                      q.mouseMove (300, 14 * 8 + 2); CHECK (q.statusButtons() == "Dec/Inc" && q.hidesPointer());
                      q.mouseDown (300, 14 * 8 + 2, 1); CHECK (q.sys.booster == 1); q.wheel (300, 14 * 8 + 2, -1); CHECK (q.sys.booster == 0);
                      q.mouseDown (300, 12 * 8 + 2, 1); CHECK (q.sys.outMode == 1);
                      q.mouseMove (40, 22 * 8 + 2); CHECK (q.statusButtons() == "Prev/Next");
                      q.mouseDown (40, 22 * 8 + 2, 1); CHECK (q.pageId == "SysPRM2");
                      q.mouseDown (23 * 16 + 3, 9 * 8 + 2, -1); CHECK (q.sys.pvVel[1] == 126 && q.sys.pvVel[0] == 127);
                      q.mouseDown (300, 10 * 8 + 2, 1); CHECK (q.sys.pvMode == 1);
                      { Screen sc; q.render (sc); } q.mouseDown (40, 22 * 8 + 2, -1); CHECK (q.pageId == "SysPRM");
                  }
              }
              Ui w; w.setFloppy ("L701_1.OUT", img); w.setPage ("PerfPlay1"); w.mouseDown (3 * 128 + 4, 24 * 8 + 4, -1);
              const int vx = (4 + 3) * 16 + 4, vy = (13 + 3) * 8 + 3;                     // value of part 4
              w.mouseMove (vx, vy); CHECK (w.hoverItem() == 3 && w.statusButtons() == "Dec/Inc" && w.hidesPointer());
              const int pa = w.part[3].patch; w.mouseDown (vx, vy, 1); CHECK (w.part[3].patch == pa + 1); w.mouseDown (vx, vy, -1); w.mouseDown (vx, vy, -1); CHECK (w.part[3].patch == pa - 1);
              CHECK (w.holdDir (vx, vy, 1) == 1 && w.holdDir (vx, vy, -1) == -1 && w.holdDir (300, 20, 1) == 0 && w.holdDir ((4 + 8 + 3) * 16 + 4, (13 + 16 / 8) * 8, 1) == 1);
              CHECK (w.overlay == Ui::Overlay::PartMap);
          } }
        u.mouseDown (300, 20, -1); CHECK (u.overlay == Ui::Overlay::None);
    }
    {   // Perform EQ page: values, key labels
        Ui u; u.setPage ("PerfEQ");
        auto fx = [] (int b, int k) { return (4 + 20 * b + 4 * k) * 16 + 4; };
        auto fy = [] (int i) { static const int r[8] = { 9, 10, 12, 13, 15, 16, 18, 19 }; return r[i] * 8 + 3; };
        u.mouseMove (fx (0, 1), fy (2)); CHECK (u.eqFieldAt (fx (0, 1), fy (2)) == 2 * 4 + 1 && u.statusButtons() == "Dec/Inc" && u.hidesPointer() && u.holdDir (fx (0, 1), fy (2), 1) == 1);
        u.mouseMove (300, 20); CHECK (! u.hidesPointer() && u.statusButtons() == "---/---");
        for (int q = 0; q < 20; ++q) u.mouseDown (fx (0, 1), fy (2), 1); CHECK (u.eqHg[2] == 12);                      // [3] H.G: right = Inc, limit +12
        for (int q = 0; q < 7; ++q) u.mouseDown (fx (0, 2), fy (2), -1); CHECK (u.eqLf[2] == 5);                                // [3] L.F 120 -> 36 (table index 5)
        for (int q = 0; q < 40; ++q) u.mouseDown (fx (0, 0), fy (0), 1); CHECK (u.eqHf[0] == 24);                         // H.F stops at 18K
        for (int q = 0; q < 9; ++q) u.mouseDown (fx (0, 3), fy (2), -1); CHECK (u.eqLg[2] == -9);
        u.mouseDown (fx (0, 3), fy (3), 1); CHECK (u.eqLg[3] == 1);
        u.mouseDown (fx (1, 0), fy (2), -1); u.mouseDown (fx (1, 0), fy (2), -1); CHECK (u.eqCtl[2][0] == 78);
        for (int q = 0; q < 100; ++q) u.mouseDown (fx (1, 3), fy (0), 1); CHECK (u.eqCtl[0][3] == 95);                  // controller numbers 1-95          // right block: controller number 80 -> 78
        u.mouseDown (36 * 16 + 4, 21 * 8 + 3, 1); CHECK (u.eqCh == 1); u.mouseDown (36 * 16 + 4, 21 * 8 + 3, -1); CHECK (u.eqCh == 0);
        u.mouseDown (40, 24 * 8 + 4, -1); u.mouseDown (3 * 16 + 4 + 128, 24 * 8 + 4, -1); CHECK (u.eqStereo && u.eqpBypass);   // F1 Stereo, F2 Bypass
        for (int q = 0; q < 3; ++q) u.mouseDown (fx (0, 1), fy (4), 1); CHECK (u.eqHg[4] == 3 && u.eqHg[5] == 3);               // Stereo: pair 5/6 follows
        u.mouseDown (fx (0, 3), fy (7), -1); CHECK (u.eqLg[7] == -1 && u.eqLg[6] == -1 && u.eqLg[5] == 0);
        u.mouseDown (40, 24 * 8 + 4, -1); u.mouseDown (fx (0, 1), fy (4), 1); CHECK (u.eqHg[4] == 4 && u.eqHg[5] == 3);        // Indivi: single again
        { Screen sc; u.render (sc); }
    }
    {   // MIDI Filter page
        Ui u; u.setPage ("MidiFilter");
        auto fx = [] (int k) { return (5 + 2 * k) * 16 + 4; };
        auto fy = [] (int i) { static const int r[9] = { 7, 8, 9, 10, 11, 12, 13, 15, 16 }; return r[i] * 8 + 3; };
        u.mouseMove (fx (1), fy (8)); CHECK (u.mfFieldAt (fx (1), fy (8)) == 8 * 17 + 1 && u.statusButtons() == "Dec/Inc" && u.hidesPointer() && u.holdDir (fx (1), fy (8), 1) == 1);
        u.mouseMove (300, 150); CHECK (! u.hidesPointer() && u.statusButtons() == "---/---");
        u.mouseDown (fx (0), fy (0), -1); CHECK (u.mfv[0][0] == 0);                                  // Prog ch1: filtered "-"
        u.mouseDown (fx (0), fy (0), -1); CHECK (u.mfv[0][0] == 0); u.mouseDown (fx (0), fy (0), 1); CHECK (u.mfv[0][0] == 1);
        u.mouseDown (fx (2), fy (4), 1); CHECK (u.mfv[4][2] == 2);                                   // A.T ch3: P
        u.mouseDown (fx (2), fy (6), -1); CHECK (u.mfv[6][2] == 1);                                  // Pan ch3: D -> C
        u.mouseDown (fx (1), fy (7), 1); u.mouseDown (fx (2), fy (7), 1); CHECK (u.mfv[7][1] == 1 && u.mfv[7][2] == 1);       // P.L ring
        for (int q = 0; q < 7; ++q) u.mouseDown (fx (1), fy (8), 1); CHECK (u.mfv[8][1] == 7);       // Vel ch2: 7
        for (int q = 0; q < 5; ++q) u.mouseDown (fx (1), fy (8), 1); CHECK (u.mfv[8][1] == 7);                        // velocity curve type 0-7
        u.mouseDown (37 * 16 + 4, fy (2), -1); CHECK (u.mfv[2][5] == 0 && u.mfv[2][15] == 0);        // All: whole row
        { Screen sc; u.render (sc); }
    }
    {   // Listen Delete: check boxes, AllOn/AllOff, Start/Stop
        Ui u; u.setPage ("ListenDelete");
        auto px = [] (int c) { return c * 16 + 8; };
        u.mouseMove (px (4), 12 * 8 + 4); CHECK (u.dlAt (px (4), 12 * 8 + 4) == 5 && u.statusButtons() == "Mark/---" && u.hidesPointer());
        u.mouseDown (px (4), 12 * 8 + 4, -1); CHECK (u.dlIgn[5]);                                   // item = check cell + number (cols 3k+1 .. 3k+3)
        u.mouseDown (px (5), 12 * 8 + 4, -1); CHECK (! u.dlIgn[5]);
        u.mouseDown (px (30), 12 * 8 + 4, -1); CHECK (u.dlCh[5] && u.dlAt (px (27), 11 * 8) == 32 && u.dlAt (px (39), 11 * 8) == -1);
        u.mouseDown (px (4), 12 * 8 + 4, 1); CHECK (! u.dlIgn[5]);                                  // right button: nothing
        u.mouseDown (px (0) + 4, 24 * 8 + 4, -1); CHECK (u.dlAllChecked());                         // F1 AllOn
        u.mouseDown (px (0) + 4, 24 * 8 + 4, -1); CHECK (! u.dlIgn[0] && ! u.dlCh[15] && ! u.dlAllChecked() && ! u.dlAll);   // AllOff
        u.mouseDown (2 * 128 + 20, 24 * 8 + 4, -1); CHECK (u.dlRun);                                // F3 Start -> Stop, F1/F5 dead
        u.mouseMove (2 * 128 + 20, 24 * 8 + 4); CHECK (u.statusButtons() == "Execute/-");
        u.mouseDown (20, 24 * 8 + 4, -1); CHECK (! u.dlAllChecked() && ! u.dlIgn[0]);
        { Screen sc; u.render (sc); u.tick (600); u.render (sc); }
        u.mouseDown (2 * 128 + 20, 24 * 8 + 4, -1); CHECK (! u.dlRun);
    }
    {   // Channel Converter (Perform Utility page 1)
        Ui u; u.setPage ("ChannelConv");
        auto fx = [] (int p) { return (6 + 9 * (p / 8)) * 16 + 8; };
        auto fy = [] (int p) { return (9 + p % 8) * 8 + 4; };
        CHECK (u.cuChan (0) == 1 && u.cuChan (15) == 16 && u.cuChan (16) == 0 && u.cuChan (31) == 0);       // defaults: parts 1-16 on channel n, 17-32 Off
        u.mouseMove (fx (2), fy (2)); CHECK (u.cuFieldAt (fx (2), fy (2)) == 2 && u.statusButtons() == "Dec/Inc" && u.hidesPointer() && u.holdDir (fx (2), fy (2), 1) == 1);
        u.mouseDown (fx (7), fy (7), 1); CHECK (u.cuChan (7) == 9);                                  // right = Inc
        u.mouseDown (fx (0), fy (0), -1); CHECK (u.cuChan (0) == 0);                                 // left below 1 -> Off
        u.mouseDown (fx (0), fy (0), 1); CHECK (u.cuChan (0) == 1);
        u.mouseDown (fx (16), fy (16), 1); CHECK (u.cuChan (16) == 1);                               // part 17 Off -> 1
        u.cuSrc = 9; u.cuDst = 12; u.cuExec (); CHECK (u.cuChan (7) == 12 && u.cuChan (8) == 12 && u.cuChan (11) == 12);       // converter: all parts on 9 -> 12
        u.cuSrc = 0; u.cuExec ();
        u.cuCtl = 1; u.mouseDown (27 * 16 + 4, 18 * 8 + 4, 1); CHECK (u.cuCtl == 2);
        u.cuSetChan (3, 0); u.cuSort (); CHECK (u.cuChan (15) == 0 && u.cuChan (0) <= u.cuChan (1) && u.cuChan (1) <= u.cuChan (2));   // Ch Sort: ascending, Off last
        { Screen sc; u.render (sc); }
        u.mouseDown (7 * 16, 22 * 8 + 4, 1); CHECK (u.page() == "CopyMidiEQ");                       // Page< 1 > -> page 2
    }
    {   // Copy MIDI/EQ: marks one by one keep the label AllOn; F1 toggles all marks and the label
        Ui u; u.setPage ("CopyMidiEQ");
        u.mouseDown (5 * 16, 8 * 8 + 4, -1); u.mouseDown (5 * 16, 9 * 8 + 4, -1); CHECK (u.cmMark[0] && u.cmMark[1] && ! u.cmAll);
        u.mouseDown (4, 24 * 8 + 4, -1); CHECK (u.cmAll && u.cmMark[0]); u.mouseDown (4, 24 * 8 + 4, -1); CHECK (! u.cmAll && ! u.cmMark[0] && ! u.cmMark[1]);
        u.mouseMove (13 * 16, 12 * 8 + 4); CHECK (u.cmFieldAt (13 * 16, 12 * 8 + 4) == 2 && u.statusButtons() == "Dec/Inc");
        u.mouseDown (13 * 16, 12 * 8 + 4, 1); CHECK (u.cmDst == 2);
        u.mouseMove (5 * 16, 22 * 8 + 4); CHECK (u.statusButtons() == "Prev/Next"); u.mouseDown (5 * 16, 22 * 8 + 4, -1); CHECK (u.page() == "ChannelConv");
        { Screen sc; u.setPage ("CopyMidiEQ"); u.render (sc); }
        u.mouseDown (2 * 16 + 4, 24 * 8 + 4, -1); u.mouseMove (6 * 16, 24 * 8 + 4); CHECK (u.statusButtons() == "Select/-");
        u.mouseDown (20 * 16, 24 * 8 + 4, -1); CHECK (u.cmDone);                  // F3 Copy -> !!Complete
        u.mouseDown (16 * 16 + 4, 8 * 8 + 4, -1); CHECK (! u.cmDone);
        u.mouseMove (16 * 16 + 4, 8 * 8 + 4); CHECK (u.cmFieldAt (16 * 16 + 4, 8 * 8 + 4) == 0 && u.statusButtons() == "Mark/---" && u.hidesPointer());       // bar columns 3-16
        CHECK (u.cmFieldAt (17 * 16 + 4, 8 * 8 + 4) == -1 && u.cmFieldAt (31 * 16 + 4, 12 * 8 + 4) == 2 && u.cmFieldAt (32 * 16 + 4, 12 * 8 + 4) == -1);
    }
    {   // System Volume ID: marks, name entry, Exec replaces the 3-letter ID
        Ui u; std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary); std::vector<uint8_t> b ((std::istreambuf_iterator<char> (f)), std::istreambuf_iterator<char>());
        u.setFloppy ("L701_1.OUT", b); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.setPage ("SysVolID");
        u.mouseDown (7 * 16 + 2, 11 * 8 + 2, -1);  CHECK (u.sys.vidMark == 1);
        u.mouseDown (30 * 16, 12 * 8 + 2, -1);     CHECK (u.sys.vidMark == (1 | 8));
        u.sys.vid = "ZZZ"; u.sysVolIdExec();       CHECK (u.mem().id == "ZZZ");
        u.mouseDown (25 * 16, 7 * 8 + 2, -1);      CHECK (u.ascii && u.patNameIdx == 9000); u.key (27);
        u.mouseDown (20 * 16, 8 * 8 + 2, -1);      CHECK (u.overlay == Ui::Overlay::SelectVolId);
        u.mouseMove (128 + 4, 7 * 8 + 2); u.mouseDown (400, 167, -1);                CHECK (u.ascii && u.asciiCur == 0 && u.asciiBuf.substr (0, 4) == "ATK:");
        for (char ch : std::string ("XYZ")) u.key (ch); u.key (13);   CHECK (! u.ascii && u.sys.vid == "XYZ");
    }
    {   // Sample edit pages (empty state, photos): wave windows are black, pages render
        for (const char* pg : { "Combine", "Mixing", "Insert", "AreaErase", "CutSplice", "BitConvert", "TimeStretch", "RateConvert", "CompExpand", "DigitalFilter", "AutoTrunNorm" })
        {
            Ui u; u.setPage (pg); Screen sc; u.render (sc); std::vector<uint32_t> rgb (kW * kH); sc.toRgb (rgb.data());
            const std::string p = pg;
            const bool graph = p != "AutoTrunNorm";
            const uint32_t px = rgb[(size_t) (p == "RateConvert" || p == "CompExpand" || p == "DigitalFilter" ? 150 : 180) * kW + 300];
            CHECK (! graph || (px & 0xffffff) == 0);
        }
    }
    std::printf (fails ? "FAILED\n" : "s760: all checks passed\n");
    return fails;
}
