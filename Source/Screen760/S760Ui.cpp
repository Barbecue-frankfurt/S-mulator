#include "S760Ui.h"
#include "../Midi760/VolumeSysex.h"
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>
#include <set>

namespace s760
{
// normal view: overview / strip scale in words per logical px: fixed 29.5 (photo 08.12.: 12264 words = 416 px; capture 10.12.: 13821 words end at x 493), longer samples are squeezed into the 461 px
// Wave line between neighbouring columns, as in the S-760 OS v2.24 (line routine at file offset 0x3EA4A, read 11.12.): the segment (x, y1)-(x+1, y2) is drawn from the upper to the lower end, one point per row;
// x = round (x1 + k * step / 256), step = floor (256 / dy): the upper half of a steep jump lies in column x, the lower half in column x+1 (switch in the middle). Flat segments (dy <= 1) set both end points.
// lo/hi = per column the highest / lowest row (already holding the column's own point); valid[c] = column has a value.
static void waveLineCols (const int* fi, const bool* valid, int cols, int* lo, int* hi)
{
    for (int c = 0; c + 1 < cols; ++c)
    {
        if (! valid[c] || ! valid[c + 1]) continue;
        int x1 = c, y1 = fi[c], x2 = c + 1, y2 = fi[c + 1];
        if (y2 < y1) { std::swap (x1, x2); std::swap (y1, y2); }
        const int dy = y2 - y1, dx = x2 - x1;
        auto put = [&] (int x, int y) { lo[x] = std::min (lo[x], y); hi[x] = std::max (hi[x], y); };
        if (std::abs (dx) >= dy) { put (x1, y1); put (x2, y2); continue; }
        const int step = (dx > 0 ? 1 : -1) * (256 / dy); int acc = x1 * 256;
        for (int y = y1; y <= y2; ++y) { put ((acc + 128) >> 8, y); acc += step; }
    }
}
static double lsWpp (long words) { return std::max (29.2, (double) std::max (1L, words) / 461.0); }
static std::string eqCodes (const std::string& str);
static const double kSmpHz[6] = { 48000, 44100, 32000, 24000, 22050, 16000 };           // Freq field: 48 / 44.1 / 32 / 24 / 22.05 / 16 kHz
static const int kSmpFcode[6] = { 0, 1, 6, 2, 3, 7 };                                    // frequency code of the sample record (as the engine reads it)
static const int kEqLfHz[25] = { 16, 20, 24, 28, 32, 36, 40, 48, 56, 64, 72, 80, 120, 160, 200, 240, 280, 320, 360, 400, 440, 480, 520, 560, 600 };
static const float kEqHfHz[25] = { 750, 1000, 1300, 1500, 1800, 2000, 2300, 2500, 3000, 3500, 4000, 5000, 6000, 7000, 8000, 9000, 10000, 11000, 12000, 13000, 14000, 15000, 16000, 17000, 18000 };
static double kEqHFz (int i) { static const double t[21] = { 750, 1000, 1500, 2000, 2500, 3000, 3500, 4000, 4500, 5000, 5500, 6000, 7000, 8000, 9000, 10000, 11000, 12000, 14000, 16000, 18000 }; return t[std::max (0, std::min (20, i))]; }
static double kEqLFz (int i) { static const double t[17] = { 16, 20, 25, 32, 40, 50, 63, 80, 100, 120, 160, 200, 250, 315, 400, 500, 600 }; return t[std::max (0, std::min (16, i))]; }
static int kAttDb (int i) { static const int t[11] = { -12, -9, -6, -3, 0, 3, 6, 9, 12, 18, 24 }; return t[std::max (0, std::min (10, i))]; }
// ---------------------------------------------------------------------------------------------------- tables
const std::vector<Ui::PageDef>& Ui::pages()
{
    // id, title, tab (0 Perform, 1 Patch, 2 Partial, 3 Sample, 4 Disk, 5 System), label of the first field in the title row
    static const std::vector<PageDef> p = {
        { "PerfPlay1", "Perform Play 1", 0, "Pform" }, { "PerfQS", "Perform Q-Sampling", 0, "Pform" }, { "ModMon", "Module Monitor", 0, "Pform" },
        { "PerfEQ", "Perform EQ", 0, "Pform" }, { "MidiMonitor", "MIDI Monitor", 0, "Pform" }, { "ChannelConv", "Channel Converter", 0, "Pform" }, { "CopyMidiEQ", "Copy MIDI/EQ", 0, "Pform" }, { "MidiFilter", "MIDI Filter", 0, "Pform" }, { "PerfUtility", "Perform Utility", 0, "Pform" }, { "QuickLoad", "Quick Load", 0, "Muted" }, { "QLoadSel", "Q-Load Select", 0, "Muted" },
        { "PatchCommon", "Patch Common", 1, "Patch" }, { "PatchSplit", "Patch Split", 1, "Patch" },
        { "PatchControl", "Patch Control", 1, "Patch" }, { "PatchQS", "Patch Q-Sampling", 1, "Patch" },
        { "PartialCommon", "Partial Common", 2, "Part1" }, { "PartialSMT", "Partial SMT", 2, "Part1" }, { "PartialQS", "Partial Q-Sampling", 2, "Part1" }, { "PartialTVA", "Partial TVA", 2, "Part1" }, { "PartialTVF", "Partial TVF", 2, "Part1" }, { "PartialLFO", "Partial LFO", 2, "Part1" },
        { "Sampling", "Sampling", 3, "Sampl" }, { "LoopSmooth", "Loop&Smoothing", 3, "Sampl" }, { "AutoTrunNorm", "Auto Trun/Norm", 3, "Sampl" },
        { "TimeStretch", "Time Stretch", 3, "Sampl" }, { "DigitalFilter", "D.Filter", 3, "Sampl" }, { "CompExpand", "Comp/Expand", 3, "Sampl" },
        { "RateConvert", "Rate Convert", 3, "Sampl" }, { "BitConvert", "Bit Convert", 3, "Sampl" }, { "Truncate", "Truncate", 3, "Sampl" },
        { "CutSplice", "Cut & Splice", 3, "Sampl" }, { "AreaErase", "Area Erase", 3, "Sampl" }, { "Insert", "Insert", 3, "Sampl" },
        { "Mixing", "Mixing", 3, "Sampl" }, { "Combine", "Combine", 3, "Sampl" }, { "ListenDelete", "Listen Delete", 0, "Pform" },
        { "DiskLoad", "Disk Load", 4, "Muted" }, { "DiskSave", "Disk Save", 4, "Muted" }, { "DiskCopy", "Disk Copy", 4, "Muted" },
        { "DiskDelete", "Disk Delete", 4, "Muted" }, { "DiskUtility", "Disk Utility", 4, "Muted" },
        { "DiskSaveSys", "Save System", 4, "Muted" }, { "DiskOptimize", "Optimize", 4, "Muted" },
        { "DiskConvert", "Convert LD[S]", 4, "Muted" }, { "DiskVolDump", "VolumeDumpFD", 4, "Muted" }, { "LoadImg", "Load IMG", 4, "Muted" }, { "LoadWave", "Load Wave", 4, "Muted" },
        { "SysPRM", "System Parameter1", 5, "Pform" }, { "SysPRM2", "System Parameter2", 5, "Pform" }, { "SysSCSI", "System SCSI", 5, "Pform" }, { "SysMIDI", "System MIDI", 5, "Pform" },
        { "SysVolID", "System Volume ID", 5, "Pform" }, { "SysLDSV", "LD/SV System PRM", 5, "Pform" },
    };
    return p;
}

const std::vector<Ui::MenuDef>& Ui::menus()
{
    // Menu window: col = first interior column, cols = interior width.  Patch, Sample, Disk and System are measured on screenshots; Partial measured on the video; Perform measured on screenshot (col 3, 17 cols, 7 items)
    static const std::vector<MenuDef> m = {
        { 0, "Perform MENU", 3, 17, { { "Perform Play", "PerfPlay1" }, { "Perform EQ", "PerfEQ" }, { "MIDI Filter", "MidiFilter" }, { "Listen Delete", "ListenDelete" },
                                        { "Perform Utility", "ChannelConv" }, { "Monitor", "ModMon" }, { "Quick Load", "QuickLoad" } } },
        { 1, "Patch MENU", 10, 16, { { "Common", "PatchCommon" }, { "Split", "PatchSplit" }, { "Control", "PatchControl" }, { "Quick Sampling", "PatchQS" } } },
        { 2, "Partial MENU", 17, 16, { { "Common", "PartialCommon" }, { "SMT", "PartialSMT" }, { "TVF", "PartialTVF" }, { "TVA", "PartialTVA" }, { "LFO", "PartialLFO" }, { "Quick Sampling", "PartialQS" } } },
        { 3, "Sample MENU", 9, 16, { { "Sampling", "Sampling" }, { "Loop&Smoothing", "LoopSmooth" }, { "Auto Trun/Norm", "AutoTrunNorm" }, { "Time Stretch", "TimeStretch" },
                                        { "Digital Filter", "DigitalFilter" }, { "Comp/Expand", "CompExpand" }, { "Rate Convert", "RateConvert" }, { "Bit Convert", "BitConvert" },
                                        { "Truncate", "Truncate" }, { "Cut & Splice", "CutSplice" }, { "Area Erase", "AreaErase" }, { "Insert", "Insert" },
                                        { "Mixing", "Mixing" }, { "Combine", "Combine" } } },
        { 4, "Disk MENU", 17, 16, { { "Load", "DiskLoad" }, { "Save", "DiskSave" }, { "Copy", "DiskCopy" }, { "Delete", "DiskDelete" }, { "Utility", "DiskUtility" },
                                      { "Save System", "DiskSaveSys" }, { "Optimize", "DiskOptimize" }, { "Convert Load", "DiskConvert" }, { "Load Wave", "LoadWave" } } },     // user 16.12. 16:13: Volume Dump FD removed, Load Wave in its place
        { 5, "System MENU", 22, 14, { { "System PRM", "SysPRM" }, { "SCSI", "SysSCSI" }, { "MIDI", "SysMIDI" }, { "Volume ID", "SysVolID" }, { "LD/SV SysPRM", "SysLDSV" } } },
        { 6, "Command", 23, 14, { { "Edit Patch", "@EditPatch" }, { "Copy", "@Copy" }, { "Delete", "@Delete" }, { "Initialize", "@Init" }, { "Disk", "@Disk" }, { "CD Player", "@CD" } } },   // Com button (capture 12.12. 14:23): x 360-599, y 36-155, red title
    };
    return m;
}

bool Ui::menuPos (const std::string& id, int& tab, int& item, int& count)
{
    for (const auto& m : menus())
        for (size_t i = 0; i < m.items.size(); ++i)
            if (id == m.items[i].second) { tab = m.tab; item = (int) i; count = (int) m.items.size(); return true; }
    return false;
}

const std::vector<std::pair<const char*, const char*>>& Ui::jumpItems()
{
    static const std::vector<std::pair<const char*, const char*>> j = {
        { "Perform Play 1", "PerfPlay1" }, { "Disk Load", "DiskLoad" }, { "Disk Save", "DiskSave" }, { "System Volume ID", "SysVolID" },
        { "*Patch Split", "PatchSplit" }, { "*Partial TVA", "PartialTVA" }, { "Listen Delete", "ListenDelete" },
        { "Loop&Smoothing", "LoopSmooth" }, { "Auto Trun/Norm", "AutoTrunNorm" }, { "Patch Q-Sampling", "PatchQS" } };
    return j;
}

Ui::Ui() { for (const auto& j : jumpItems()) jumpList.push_back ({ j.first, j.second }); for (int p = 0; p < 16; ++p) { part[p].ch = p + 1; ppLP[p] = 21; ppUP[p] = 108; ppLW[p] = ppUW[p] = 0; } mmClear(); qlInit(); }

bool Ui::titleDim() const { return (pageId == "LoopSmooth" && lsWide) || pageId == "QLoadSel" || overlay != Overlay::None || ascii || selSample || selPatch || svDialog() || (pageId == "Sampling" && sampSt != SampSt::Idle) || (pageId == "LoopSmooth" && qsLoop) || (tsLike() && tsSearch) || (pageId == "BitConvert" && bcSearch) || ((pageId == "Truncate" || pageId == "AreaErase") && trSearch) || (pageId == "CutSplice" && csSearch) || sysDump; }       // greyed (cyan) title buttons, e.g. while sampling (screenshots)
bool Ui::comLive() const { return ! titleDim() && pageId != "DiskLoad" && pageId != "DiskSave" && pageId != "SysLDSV" && pageId != "PerfQS" && pageId != "CopyMidiEQ"; }      // same rule as the drawn Com button

// ---- non-volatile internal memory (user 12.12.: loaded data is kept; only Load with clearing the memory replaces it)
bool Ui::memPersistent() const
{
    if (memLoaded) return true;
    return blankMem && ! floppy.volumes.empty() && ! floppy.volumes[0].samples.empty();          // sampled sounds before any Load
}

std::vector<uint8_t> Ui::memoryImage() const
{
    if (! memPersistent()) return {};
    return saveMemory (memLoaded ? memVol : floppy.volumes[0]);
}

bool Ui::restoreMemory (const std::vector<uint8_t>& img)
{
    DiskVolume v;
    if (! loadMemory (img, v)) return false;
    memVol = std::move (v); memLoaded = true; curPartial = 0;
    if (! floppy.ok) { floppy = Floppy(); floppy.ok = true; floppy.volumes.resize (1); blankMem = true; }      // no disk in the drive: the pages need a (blank) floppy object, as at an empty start
    ldIntSec = std::max (0.0, 363.8 - memVol.usedSec);
    if (! memVol.perfMaps.empty()) { curPerf = 0; const auto& m = memVol.perfMaps[0]; for (int p = 0; p < 16; ++p) { part[p] = PartSt(); part[p].patch = m.patch[p]; part[p].ch = std::max (1, m.chan[p]); cuOff[p] = m.chan[p] == 0; part[p].lev = m.level[p]; } }
    if (onSound) onSound (std::make_shared<const DiskVolume> (memVol));
    sendAllParts(); publishParts();
    return true;
}

uint64_t Ui::memStamp() const
{
    if (! memPersistent()) return 0;
    return memoryHash (memLoaded ? memVol : floppy.volumes[0]);
}

const Ui::PageDef* Ui::def() const
{
    for (auto& p : pages()) if (pageId == p.id) return &p;
    return &pages()[0];
}

std::string Ui::title() const { if (pageId == "PerfPlay1") return "Perform Play " + std::to_string (ppPage); if (pageId == "LoopSmooth" && fromSampling) return "Sampling Loop"; if (pageId == "Sampling") return sampSt == SampSt::Working && rec->state() != Recorder::Rec ? "**Sampling**" : "Sampling"; return def()->title; }

void Ui::setPage (const std::string& id)
{
    { bool was = isPartPage() || pageId == "PartialQS"; const std::string prev = pageId;
      if (! was) { const bool fromPP = prev.rfind ("Perf", 0) == 0 || prev.rfind ("Patch", 0) == 0; partFromPatch = fromPP; } }   // Partial pages opened from Perform / Patch (Jump, Edit Partial): Global allowed
    { const std::string old = pageId;
      for (auto& p : pages()) if (id == p.id) { pageId = id; break; }
      if (old != pageId) { tsCur = -1; tsHas = false; tsTime = -1; tsZoomOn = false; tsDrag = false; }   // wave area: cursor / marked area / Current Point belong to the page (GUESS)
      if (inWaveLike() && (memLoaded || floppy.ok) && loopSampleBase() >= 0) { if (inS1 < 0) inS1 = loopSampleBase(); if (inS2 < 0) inS2 = loopSampleBase(); }   // the sources start on the Destin sample (capture 13.12. 11:40), then they are independent of it (user 14.12., manual OP-760-1 p.4-9: 1 destination + 2 source samples)
    }
    cmDone = false; sysDone = false; atnSt = 0; tsSearch = false; tsSt = 0; pkIdx = 0;
    overlay = Overlay::None; menuTab = -1; hoverIdx = -1;
    if (pageId != "Sampling" && pageId != "LoopSmooth") quickSamp = false;
    if (pageId != "LoopSmooth") { qsLoop = false; lsGraph = false; lsWide = false; }
    if (pageId != "LoopSmooth" && ! qsLoop && (memLoaded || (floppy.ok && ! floppy.volumes.empty())) && mem().keyOnMode != 0) { mem().keyOnMode = 0; qlKeyOn = 0; if (onSound) onSound (std::make_shared<const DiskVolume> (mem())); }      // leaving the Loop page: key on mode back to normal
    if (pageId != "Sampling" && (sampSt == SampSt::Armed || sampSt == SampSt::Working)) { rec->cancel(); sampSt = SampSt::Idle; }       // leaving the page cancels the recording
}

void Ui::go (const std::string& id)
{
    if (! id.empty() && id[0] == '@')                     // Command menu (Com)
    {
        if (id == "@Copy" || id == "@Delete") { initCmd = id == "@Copy" ? 1 : 2; overlay = Overlay::Init; menuTab = -1; hoverIdx = -1; menuCur = -1; initTop = 0; initCur = 0; initMarks.reset(); initVolInfo = false; initAsk = false; }      // manual Adv. 5-2: the same list as Initialize
        else if (id == "@CD") { dlgHead = "Not Supported."; dlgHeadCol = 13; tsMsg = " Change Drive"; svSt = SvSt::CantExec; }   // Supplemental p.20: the current drive is no CD-ROM -> "Not Supported. Please change current Drive" (layout GUESS; the emulator has no CD-ROM)
        if (id == "@Init") { initCmd = 0; initAsk = false; overlay = Overlay::Init; menuTab = -1; hoverIdx = -1; menuCur = -1; initTop = 0; initCur = 0; initMarks.reset(); initVolInfo = false; }
        else if (id == "@Disk") { overlay = Overlay::TabMenu; menuTab = 4; menuCur = lastItem[4]; hoverIdx = -1; }      // GUESS 12.12.: "Disk" opens the Disk menu (manual: accesses the displays of Disk mode)
        else if (id == "@EditPatch") setPage ("PatchCommon");                                                          // GUESS 12.12.: Edit Patch = the Patch pages
        else if (id == "@EditPartial") { setPage ("PartialCommon"); partFromPatch = true; }          // manual Adv. 5-8: Patch command, the Partial displays (Global allowed)
        else if (id == "@EditSample") { const int pi = std::max (0, curPartial); if (pi < (int) mem().partials.size()) for (int k = 0; k < 4; ++k) if (mem().partials[(size_t) pi].smp[k] >= 0) { smpTarget = mem().partials[(size_t) pi].smp[k]; break; } setPage ("LoopSmooth"); }   // Partial command: the Sample displays with the partial's sample (GUESS: Loop page)
        else if (id == "@Rename" && [&] { const auto& pn = mem().patchNames; const int pi = curPatch;
                                          if (pi < 0 || pi >= (int) pn.size()) return true; for (char c : pn[(size_t) pi]) if (c != ' ' && c != 0) return false; return true; } ())
        { overlay = Overlay::None; menuTab = -1; hoverIdx = -1; return; }                                // manual Adv. 5-7: "cannot be accessed for unnamed Patches"
        else if (id == "@Rename" || id == "@Template" || id == "@Stereo") { cmdKind = id == "@Rename" ? 1 : id == "@Template" ? 2 : 3; cmdAsk = 0; cmdSel = -1; cmdMsg.clear(); overlay = Overlay::Cmd; menuTab = -1; hoverIdx = -1; menuCur = -1;
                                                                             if (cmdKind == 3) { cmdSrc1 = std::max (0, smpTarget); cmdSrc2 = cmdSrc1 + 1;          // Source2 = the -L/-R partner of Source1 if there is one (photo 15:04: 25 "-R" / 24 "-L"), else the next sample (GUESS)
                                                                               const auto& sv = mem().samples; if (cmdSrc1 < (int) sv.size()) { std::string nm = sv[(size_t) cmdSrc1].name; while (! nm.empty() && nm.back() == ' ') nm.pop_back();
                                                                               if (nm.size() >= 2 && ! std::isalnum ((unsigned char) nm[nm.size() - 2]) && nm[nm.size() - 2] != ' ' && (nm.back() == 'L' || nm.back() == 'R')) { std::string o = nm; o.back() = nm.back() == 'L' ? 'R' : 'L';
                                                                               for (size_t k = 0; k < sv.size(); ++k) { std::string t = sv[k].name; while (! t.empty() && t.back() == ' ') t.pop_back(); if (t == o) { cmdSrc2 = (int) k; break; } } } } } }
        return;                                                                                                        // Copy / Delete / CD Player: not built yet
    }
    if (id == "LoadImg")                                  // Disk menu "Load IMG": Finder dialog at once, the image appears as the floppy (FDD) in the Disk Load list
    {
        setPage ("DiskLoad");
        if (onOpenImage) onOpenImage(); else { imgMsg = "Not available here"; imgMsgErr = true; }
        return;
    }
    setPage (id);                                                                      // user 17.12.: every partial page shows the partial being edited (Q-Sampling no longer jumps to the next free one)
}

// ---------------------------------------------------------------------------------------------------- geometry
static int rowStep (int n) { return 5 + 2 * n <= 24 || n == 10 ? 2 : 1; }          // short menus: an empty row between the items, the long Sample menu: none
static const int kTabCol[7] = { 0, 8, 14, 22, 29, 34, 40 };       // first column of each tab, incl. separator before the next

int Ui::tabAt (int x, int y) const
{
    if (y < 8 || y >= 16 || pageId == "PerfQS" || (pageId == "LoopSmooth" && qsLoop)) return -1;       // Q-Sampling (photo): the main tabs are greyed out and cannot be selected
    const int c = x / kCellW;
    for (int t = 0; t < 6; ++t) if (c >= kTabCol[t] && c < kTabCol[t + 1]) return t;
    return -1;
}

// Cyan button under the pointer in a dithered window (user 15.12. 13:38, photo 13:21): the text in the cyan block is cut out - it shows the black / blue checkerboard
// of the window behind it. The text is drawn in Magenta first; every Magenta pixel inside the block becomes the checkerboard colour of that pixel (same pattern as Screen::dither).
static void ditherText (Screen& s, int x, int y, int w, int h)
{
    for (int yy = std::max (0, y); yy < std::min (kH, y + h); ++yy)
        for (int xx = std::max (0, x); xx < std::min (kW, x + w); ++xx)
            if (s.at (xx, yy) == (uint8_t) Magenta) s.pixel (xx, yy, (((xx >> 1) + yy) & 1) ? Blue : Black);
}

// F1 Correct: pitch of the sample by autocorrelation (normalised difference function, YIN-like) over up to 16384 words from the loop
// (or the middle of the data); the result is the key number and the cents to it (manual Adv. 3-55; method GUESS).
void Ui::rcCorrect()
{
    const int q = loopSample();
    if (q < 0) return;
    const auto& sm = mem().samples[(size_t) q];
    static const double kHz[8] = { 48000, 44100, 24000, 22050, 30000, 15000, 32000, 16000 };
    const double fs = kHz[sm.fcode & 7];
    const long N = (long) sm.pcm.size();
    if (N < 512) { rcDetNote = -1; return; }
    long a = sm.susE - sm.susS > 1024 ? sm.susS : N / 4, b = std::min (N, a + 16384L);
    if (b - a < 1024) { a = 0; b = std::min (N, 16384L); }
    const int W = (int) std::min (4096L, (b - a) / 2), maxLag = std::min (W, (int) (fs / 30.0)), minLag = std::max (2, (int) (fs / 4200.0));
    std::vector<double> d ((size_t) maxLag + 1, 0.0);
    for (int tau = 1; tau <= maxLag; ++tau) { double acc = 0; for (int i = 0; i < W; ++i) { const double x = sm.pcm[(size_t) (a + i)] - sm.pcm[(size_t) (a + i + tau)]; acc += x * x; } d[(size_t) tau] = acc; }
    double run = 0; int best = -1;
    std::vector<double> nd ((size_t) maxLag + 1, 1.0);
    for (int tau = 1; tau <= maxLag; ++tau) { run += d[(size_t) tau]; nd[(size_t) tau] = run > 0 ? d[(size_t) tau] * tau / run : 1.0; }
    for (int tau = minLag; tau < maxLag; ++tau) if (nd[(size_t) tau] < 0.15) { while (tau + 1 < maxLag && nd[(size_t) tau + 1] < nd[(size_t) tau]) ++tau; best = tau; break; }
    if (best < 0) { double mn = 1e9; for (int tau = minLag; tau < maxLag; ++tau) if (nd[(size_t) tau] < mn) { mn = nd[(size_t) tau]; best = tau; } }
    double t = best;
    if (best > 1 && best < maxLag) { const double y0 = nd[(size_t) best - 1], y1 = nd[(size_t) best], y2 = nd[(size_t) best + 1], den = y0 - 2 * y1 + y2; if (std::fabs (den) > 1e-12) t += 0.5 * (y0 - y2) / den; }
    const double f0 = fs / t, midi = 69.0 + 12.0 * std::log2 (f0 / 440.0);
    rcDetNote = std::max (21, std::min (108, (int) std::lround (midi))); rcDetCent = (int) std::lround ((midi - rcDetNote) * 100.0); rcDetSmp = q;
}

int Ui::vdRowAt (int x, int y) const
{
    if (pageId != "DiskVolDump" || overlay != Overlay::None || x < 0 || y < 0) return -1;
    const int r = y / kCellH - 8;
    return r >= 0 && r < 8 && x >= 2 * kCellW && x < 30 * kCellW ? r : -1;
}

void Ui::drawVolDump (Screen& s) const                     // layout GUESS (no photo): list of the 8 dump places like the Disk Load file list
{
    s.cellFill (7, 2, 28, 1, Yellow); s.text (7, 3, "No.", Blue); s.text (7, 8, "Volume Name", Blue); s.text (7, 24, "Time", Blue);
    const int hr = vdRowAt (mx, my);
    for (int i = 0; i < 8; ++i)
    {
        const int r = 8 + i;
        if ((vdMark >> i) & 1) s.text (r, 1, "\x90", White);
        if (i == hr) s.cellFill (r, 6, 22, 1, White);
        s.field (r, 3, 2, std::to_string (i + 1), White, -1, Align::Right); s.text (r, 5, ":", White);
        const bool u = (vdUsed >> i) & 1;
        const DiskVolume& v = vdSlot[(size_t) i];
        s.text (r, 6, u ? (v.id + ":" + v.name).substr (0, 16) : std::string ("------Blank-----"), i == hr ? Blue : White);
        if (u) s.field (r, 23, 5, timeStr (v.usedSec), i == hr ? Blue : White, -1, Align::Right);
    }
    if (! vdMsg.empty()) { s.textPx (26, 16, "!!", Red, 8); s.text (2, 3, vdMsg, Red); }
}

const Ui::MenuDef& Ui::menuOf (int t) const
{
    if (t != 6) return menus()[(size_t) t];
    // Command menu per mode (manual Adv. chapter 5): Perform = capture 12.12. 14:23; Patch / Partial / Sample: the commands of the manual + the common ones (window wider, GUESS)
    // photos 15.12. (mouse operation): the window ends at x 596 and grows to the left with the longest entry; no CD Player, no Initialize in Sample
    static const MenuDef patch { 6, "Command", 20, 17, { { "Edit Partial", "@EditPartial" }, { "Copy", "@Copy" }, { "Delete", "@Delete" }, { "Initialize", "@Init" }, { "Disk", "@Disk" }, { "Rename Partials", "@Rename" } } };      // photo 14:51
    static const MenuDef partial { 6, "Command", 24, 13, { { "Edit Sample", "@EditSample" }, { "Copy", "@Copy" }, { "Delete", "@Delete" }, { "Initialize", "@Init" }, { "Disk", "@Disk" }, { "Template", "@Template" } } };            // photo 15:03
    static const MenuDef sample { 6, "Command", 20, 17, { { "Copy", "@Copy" }, { "Delete", "@Delete" }, { "Disk", "@Disk" }, { "Set Stereo/Mono", "@Stereo" } } };                                                                // photo 15:04
    int tab = 0; for (const auto& p : pages()) if (pageId == p.id) tab = p.tab;
    return tab == 1 ? patch : tab == 2 ? partial : tab == 3 ? sample : menus()[6];
}

const std::vector<std::string>& Ui::keyOnList() const
{
    static const std::vector<std::string> none, ts = { "KeyStr", "KeyLp", "KeyEnd", "KeyR-L", "KeyR-E", "KeyF-T", "KeyTo" },
        bt = { "KeyStr", "KeyLp", "KeyR-L", "KeyR-E", "KeyF-T", "KeyTo" }, im = { "KeyStr", "KeyLp", "KeyEnd", "KeyR-L", "KeyR-E", "KeyFT1", "KeyFT2" };
    if (pageId == "TimeStretch" || pageId == "CutSplice" || pageId == "AreaErase") return ts;     // manual Adv. 3-50 / 3-58 / 3-59
    if (pageId == "BitConvert" || pageId == "Truncate") return bt;                                 // Adv. 3-56 / 3-57
    if (pageId == "Insert" || pageId == "Mixing") return im;                                       // Adv. 3-61 / 3-63
    return none;
}

void Ui::keyOnApply()
{
    const auto& l = keyOnList();
    if (l.empty() || ! (memLoaded || floppy.ok)) return;
    const std::string m = l[(size_t) std::min (pkIdx, (int) l.size() - 1)];
    auto& v = mem();
    long f = 0, t = -1;
    if (pageId == "TimeStretch") { f = tsFrom; t = tsTo; }
    else if (pageId == "Truncate" || pageId == "AreaErase") { f = trFrom; t = trTo; }
    else if (pageId == "BitConvert") { f = bcFrom; t = bcTo; }
    else if (pageId == "CutSplice") { f = csFrom; t = csTo; }
    else if (m == "KeyFT2") { f = inF2; t = inT2; }                                                // GUESS: the range of source 2 on the played sample
    else { f = inF1; t = inT1; }
    static const char* names[5] = { "KeyStr", "KeyLp", "KeyEnd", "KeyR-L", "KeyR-E" };
    int code = 0; for (int k = 0; k < 5; ++k) if (m == names[k]) code = k;
    if (m == "KeyF-T" || m == "KeyFT1" || m == "KeyFT2") code = 5;
    if (m == "KeyTo") code = 6;
    v.keyOnMode = code; v.keyFrom = f; v.keyTo = t;
    if (onSound) onSound (std::make_shared<const DiskVolume> (v));
}

bool Ui::smtStereoAt (int x, int y, int& comp) const
{
    if (x < 0 || y < 0 || ! partHave()) return false;
    const int r = y / kCellH, c = x / kCellW;
    if ((r != 8 && r != 10) || c < 1 || c > 4) return false;                                    // "*[1]" / "*[3]": columns 1-4 (photo layout)
    comp = r - 8; return true;
}

bool Ui::smtIsPair (int i) const
{
    const auto& v = mem();
    if (i < 0 || i + 1 >= (int) v.samples.size()) return false;
    auto tr = [] (std::string s) { while (! s.empty() && s.back() == ' ') s.pop_back(); return s; };
    const std::string a = tr (v.samples[(size_t) i].name), b = tr (v.samples[(size_t) i + 1].name);
    auto dash = [] (char c) { return c == '-' || c == '\x7f'; };                                   // disk data: 0x7f + L/R (L701_1 "Ind Sn"), "-" accepted too
    return a.size() > 2 && b.size() > 2 && dash (a[a.size() - 2]) && a.back() == 'L' && dash (b[b.size() - 2]) && b.back() == 'R' && a.substr (0, a.size() - 2) == b.substr (0, b.size() - 2);
}

bool Ui::smtStereoStep (int comp, int dir)
{
    auto& v = mem();
    if (v.partials.empty()) return false;
    auto& pa = v.partials[(size_t) std::max (0, std::min ((int) v.partials.size() - 1, curPartial))];
    const int n = (int) v.samples.size(), cur = pa.smp[comp];
    for (int s = 1; s <= n; ++s)                                                                // Dec searches 512 -> 1, Inc 1 -> 512 (manual Adv. 3-24), wrapping
    {
        const int i = ((cur < 0 ? (dir > 0 ? -1 : 0) : cur) + dir * s + 2 * n) % n;
        if (! smtIsPair (i)) continue;
        pa.smp[comp] = i; pa.smp[comp + 1] = i + 1;
        if (onSound) onSound (std::make_shared<const DiskVolume> (v));
        return true;
    }
    return false;
}

int Ui::markButton (int x, int y) const
{
    if (overlay != Overlay::Mark || markAsk < 0 || y < 109 || y >= 123) return 0;
    if (x >= 202 && x < 294) return 1;
    if (x >= 314 && x < 390) return 2;
    return 0;
}

std::string Ui::markName() const
{
    std::string t = title();
    if (isPatchPage() || isPartPage()) t = "*" + t;                     // GUESS: the "*" of "*Patch Split" / "*Partial TVA" marks the pages of the current patch / partial
    if (t.size() > 19) t.resize (19);
    return t;
}

int Ui::fieldAt (int x, int y) const
{
    if (y < 24 || y >= 32) return -1;
    const int c = x / kCellW;
    if (c >= 19 && c <= 24) return 0;
    if (c >= 26 && c <= 29) return 1;
    if (c >= 31 && c <= 34) return 2;
    if (c >= 36 && c <= 39) return 3;
    return -1;
}

// Pull-down window (measured on a screenshot of the Patch menu): outer black 1 px (2 px at the sides), white 2 px (4 px at the sides), black 1 px (2 px),
// then the blue interior.  The interior is whole cells: cols x rows, starting on row 3 (the green title bar).  Shadow: black, 8 px right, 4 px down.
// Rectangle = outer edge of the frame.

// ---- Disk Load demo data (measured on screenshots of a real S-760: drives HD0-HD6, ME7, FDD; files of HD1 and HD2)
namespace
{
struct DFile { std::string id, name, time; int src = -1; };     // src: number of the volume / item on the disk (the ID filter and the target lists change the order)
const std::vector<DFile>& demoHd1()
{
    static const std::vector<DFile> v = {
        { "MLT", "Rock MLT Set", "21,9" }, { "MLT", "Funk MT Set", "22,4" }, { "MLT", "NAge MT Set", "14,3" }, { "MLT", "Rap MT Set", "22,4" },
        { "MLT", "Orch.MT Set", "14,4" }, { "PFM", "Rhodes Menu", "21,5" }, { "PFM", "Mallets Menu", "13,7" }, { "STR", "StringOrch", "22,1" },
        { "STR", "Pizz Strings", "21,8" }, { "STR", "Trem Strings", "14,5" }, { "BRS", "Saxes Menu", "13,1" }, { "BRS", "Mellow Horns", "13,8" },
        { "BRS", "Tuba&Tbone", "13,0" }, { "GTR", "Classh GTR", "18,5" }, { "GTR", "6 Str GTR", "12,1" }, { "BS ", "Acoustic BS", "13,1" } };
    return v;
}
const std::vector<DFile>& demoHd2()
{
    static const std::vector<DFile> v = {
        { "MOO", "G Basses", "9,9" }, { "JD8", "JD800 Sounds", "19,4" }, { "106", "Best of Juno", "9,8" }, { "EM ", "II Voices", "22,4" },
        { "EM ", "2 Strings", "14,6" }, { "M.C", "Micro-Comp 2", "22,6" }, { "M.C", "Micro-Comp 1", "20,1" }, { "MIX", "303/Dr./MS10", "9,3" },
        { "EM ", "Noises", "19,4" }, { "SYN", "Logan String", "17,0" }, { "SYN", "Mini Kor 700", "18,4" }, { "EM ", "II Classical", "10,3" },
        { "STR", "Strings", "19,4" }, { "PNO", "Acoustic Pno", "22,2" }, { "U20", "Synth set", "5,7" }, { "D50", "D-50 bank", "22,4" } };
    return v;
}
}

struct Ui::Drv { std::string label; int total; double freeSec; std::vector<DFile> files; };
struct Ui::InfoLine { int indent; std::string text; };

std::vector<Ui::Drv> Ui::driveList() const
{
    std::vector<Drv> d;
    const bool demo = splitDemo;
    d.push_back ({ "HD0:------------", 0, 0.0, {} });
    d.push_back ({ "HD1:------------", demo ? 26 : 0, 6092.0, demo ? demoHd1() : std::vector<DFile>() });
    d.push_back ({ "HD2:------------", demo ? 17 : 0, 6260.1, demo ? demoHd2() : std::vector<DFile>() });
    for (int i = 3; i <= 6; ++i) d.push_back ({ "HD" + std::to_string (i) + ":------------", 0, 0.0, {} });
    d.push_back ({ "ME7: S-760 Self ", 0, 0.0, {} });
    d.push_back ({ "FDD:-FloppyDisk-", 0, 0.0, {} });         // no real floppy in the standalone
    Drv f { "IMG:-File-      ", 0, 0.0, {} };
    const int tg = pageId == "DiskLoad" ? std::max (0, std::min (7, tgSel)) : 0;      // Disk Load target (manual Advanced p.3-70, item 59)
    auto itemFile = [] (const std::string& nm, double sec, int src) { DFile x; if (nm.size() > 3 && nm[3] == ':') { x.id = nm.substr (0, 3); x.name = nm.substr (4); } else x.name = nm; x.time = timeStr (sec); x.src = src; return x; };
    if (diskOk() && tg > 0 && ! floppy.volumes.empty())     // a target other than Volume: the performances / patches / partials / samples of the disk
    {
        const auto il = itemList (floppy.volumes[0], tg);
        for (int i = 0; i < (int) il.size(); ++i) { f.files.push_back (itemFile (il[(size_t) i].first, il[(size_t) i].second, i)); ++f.total; }
    }
    else if (diskOk())                                       // the imported disk image: every volume is a file (a disk without a volume shows none)
        for (int i = 0; i < (int) floppy.volumes.size(); ++i) { const auto& v = floppy.volumes[(size_t) i]; if (v.noVol) continue; f.files.push_back ({ v.id, v.name, timeStr (v.usedSec), i }); ++f.total; }
    d.push_back (std::move (f));
    for (int i = 0; i <= 6; ++i)                             // Roland S-760/S-770 hard disk or CD-ROM (L-CDP library CDs): volumes as files (format measured 14.12., RolandHd.h)
        if (const RolandHd* h = rolandAt (i))
        {
            Drv& v = d[(size_t) i]; std::string nm = h->label; nm.resize (12, ' ');
            const bool cd = onCd && onCd().id == i;
            v.label = std::string (cd ? "CD" : "HD") + std::to_string (i) + ":" + nm; v.freeSec = h->freeSec; v.files.clear(); v.total = 0;
            if (tg > 0) { const auto& il = h->items (tg); for (int k = 0; k < (int) il.size(); ++k) { v.files.push_back (itemFile (il[(size_t) k].first, il[(size_t) k].second, k)); ++v.total; } }
            else for (int k = 0; k < (int) h->vols.size(); ++k) { const auto& x = h->vols[(size_t) k]; v.files.push_back ({ x.id, x.name, timeStr (x.sec), k }); ++v.total; }
        }
    if (onHd)                                                // S-760 hard disk images of the Options (section S-760)
        for (int i = 0; i <= 6; ++i)
        {
            if (rolandAt (i)) continue;
            const CdDev h = onHd (i);
            if (h.size == 0) continue;
            std::string nm = h.name; uint8_t hd[0x120] = {};
            // blank S-760 hard disk images (user 14.12. 16:11, "HD00..HD60_512 Roland S760.img"): "S770 MR25A" at 4, "S-760 System Disk Ver. 2.24" at 0x20,
            // at 0x100 the disk name "ID0:Mendonca 00 " (16 chars), at 0x110 a 32-bit number 0x1214d4 (GUESS: free 512-byte sectors). Volumes of a filled disk: format not known yet (no files listed).
            if (h.read && h.read (0, sizeof hd, hd) && std::memcmp (hd + 4, "S770", 4) == 0 && hd[0x103] == ':')
            {
                nm.assign ((const char*) hd + 0x104, 12);
                const uint32_t fr = (uint32_t) hd[0x110] | ((uint32_t) hd[0x111] << 8) | ((uint32_t) hd[0x112] << 16) | ((uint32_t) hd[0x113] << 24);
                d[(size_t) i].freeSec = (double) fr * 512.0 / 88200.0;                                  // GUESS: seconds at 44.1 kHz mono
            }
            for (auto& c : nm) if ((unsigned char) c < 32 || (unsigned char) c > 126) c = ' ';
            nm.resize (12, ' ');
            d[(size_t) i].label = "HD" + std::to_string (i) + ":" + nm;
        }
    if (onCd)                                                // the ISO of the CD-ROM drive (Options) takes its SCSI ID (GUESS: label "CDn:" + name, like "HDn:")
    {
        const CdDev c = onCd();
        if (c.id >= 0 && c.id <= 6 && c.size == 0 && ! (onHd && onHd (c.id).size > 0)) d[(size_t) c.id].label = "CD" + std::to_string (c.id) + ":------------";       // drive without a disk (GUESS)
        if (c.id >= 0 && c.id <= 6 && c.size > 0 && ! rolandAt (c.id)) { std::string nm = c.name; nm.resize (12, ' '); d[(size_t) c.id].label = "CD" + std::to_string (c.id) + ":" + nm; }   // Roland CDs keep their disk name
    }
    if (! idSel.empty())                                     // ID filter of Disk Load (Select Volume ID): only the files with that ID, the drives of the host stay complete
        for (size_t i = 0; i < d.size(); ++i)
            if (i != 9 && ! d[i].files.empty())
            {
                std::vector<DFile> k;
                for (const auto& fl : d[i].files) { std::string t = fl.id; while (! t.empty() && t.back() == ' ') t.pop_back(); if (t == idSel) k.push_back (fl); }
                d[i].files = std::move(k); d[i].total = (int) d[i].files.size();
            }
    return d;
}

std::vector<int> Ui::availDrives() const
{
    std::vector<int> a;
    for (int i = 0; i <= 9; ++i) a.push_back (i);                    // HD0-HD6, ME7, FDD and "IMG File" (opens the Finder)
    return a;
}

// Contents of a Volume (Disk File Info): Volume line, Performance lines, Patch lines.  HD2 "Best of Juno" measured (the 18 patch names in the
// middle are placeholders, only A11-A44 and B64-B78 were visible on the photos); the floppy gives its real names.
std::vector<Ui::InfoLine> Ui::infoLines (int file, int& nVol, int& nPerf, int& nPatch) const
{
    std::vector<InfoLine> v;
    nVol = nPerf = nPatch = 0;
    const auto dl = driveList();
    if (diskCd < 0 || file < 0 || file >= (int) dl[(size_t) diskCd].files.size()) return v;
    const auto& f = dl[(size_t) diskCd].files[(size_t) file];
    const std::string vn = f.id + ":" + f.name;
    v.push_back ({ 0, vn });
    nVol = 1;
    if (diskCd == 9)
    {
        const auto& dv = floppy.volumes[(size_t) file];
        for (const auto& n : dv.perfNames) v.push_back ({ 1, n });
        for (const auto& n : dv.patchNames) v.push_back ({ 2, n });
        nPerf = dv.nPerf; nPatch = dv.nPatch;
        return v;
    }
    v.push_back ({ 1, vn }); nPerf = 1;
    if (diskCd == 2 && file == 2)
    {
        static const char* names[32] = { "A11", "A12", "A13", "A14", "A17", "A24", "A27", "A31", "A44", "A45", "A51", "A54", "A55", "A57", "A61", "A63",
                                         "A65", "A67", "A74", "A75", "A77", "A81", "A84", "A85", "A87", "A88", "B11", "B64", "B72", "B75", "B77", "B78" };
        for (const char* n : names) v.push_back ({ 2, std::string ("106:Voice ") + n });
        nPatch = 32;
    }
    return v;
}

void Ui::setFloppy (const std::string& fileName, std::vector<uint8_t> bytes)
{
    Floppy f;
    if (! parseFloppy (fileName, std::move (bytes), f)) { imgMsg = f.error.empty() ? "Cannot read disk image" : f.error; imgMsgErr = true; imgMsgMs = 0; return; }
    if (blankMem)                                                // the sounds sampled so far stay in the internal memory
    {
        if (! floppy.volumes.empty() && ! floppy.volumes[0].samples.empty()) { memVol = floppy.volumes[0]; memLoaded = true; ldIntSec = std::max (0.0, 363.8 - memVol.usedSec); }
        blankMem = false; floppy = Floppy();
    }
    if (floppy.ok && ! floppy.volumes.empty() && f.volumes[0].multiDisk && floppy.volumes[0].multiDisk && f.volumes[0].diskNo != floppy.volumes[0].diskNo
        && f.volumes[0].name == floppy.volumes[0].name && f.volumes[0].samples.size() == floppy.volumes[0].samples.size() && mergeDisk (floppy.volumes[0], f.bytes))
    {   // next disk of the set that is in the drive: its blocks are added to the wave memory
        // the internal memory stays as it is: the added blocks reach it with the next Load
        diskImgs[f.volumes[0].diskNo] = { fileName, f.bytes };
        imgMsg = "Added disk " + std::to_string (f.volumes[0].diskNo + 1) + " of the set  " + fileName; imgMsgErr = false;
        return;
    }
    floppy = std::move (f); curPartial = 0;
    diskImgs.clear(); diskImgs[floppy.volumes[0].diskNo] = { fileName, floppy.bytes };
    saveMarks = (1u << std::min<size_t> (16, floppy.volumes.size())) - 1; svSt = SvSt::Idle;
    if (! memLoaded) curPartial = 0;
    if (diskCd < 0) diskCd = 9;                         // the chosen drive stays; only "No Drive" switches to IMG File after an image was opened
    if (diskCd == 9) diskMarks = 0;
    selPart = -1;
    for (int p = 0; p < 16; ++p)
    {
        part[p] = PartSt(); part[p].ch = p + 1; cuOff[p] = false;
        if (! memLoaded && floppy.volumes[0].hasMap) { curPerf = 0; part[p].patch = floppy.volumes[0].partPatch[p]; part[p].ch = std::max (1, floppy.volumes[0].partChan[p]); cuOff[p] = floppy.volumes[0].partChan[p] == 0; part[p].lev = floppy.volumes[0].partLevel[p]; }
    }
    imgMsg = "Loaded  " + fileName; imgMsgErr = false;
}

const Ui::PerfX& Ui::perfXDef() { static const PerfX d = Ui().perfXNow(); return d; }      // the values of a new performance

Ui::PerfX Ui::perfXNow() const
{
    PerfX x;
    std::memcpy (x.mf, mfv, sizeof x.mf);
    for (int e = 0; e < 8; ++e) { x.hf[e] = eqHf[e]; x.hg[e] = eqHg[e]; x.lf[e] = eqLf[e]; x.lg[e] = eqLg[e]; }
    return x;
}

void Ui::perfXSet (const PerfX& x, bool mf, bool eq)
{
    if (mf) std::memcpy (mfv, x.mf, sizeof x.mf);
    if (eq) for (int e = 0; e < 8; ++e) { eqHf[e] = x.hf[e]; eqHg[e] = x.hg[e]; eqLf[e] = x.lf[e]; eqLg[e] = x.lg[e]; }
}

// Copy MIDI/EQ (manual Adv. p.5-6): the marked parameters (MIDI Filter / EQ) of the current performance go to "Copy to" (1-64, All = every performance)
void Ui::cmCopy()
{
    const PerfX now = perfXNow();
    const int n = std::max (1, (int) mem().perfMaps.size());
    for (int d = 0; d < (cmDst == 65 ? std::max (64, n) : 1); ++d)
    {
        const int t = cmDst == 65 ? d : cmDst - 1;
        if (t == curPerf) continue;
        auto it = perfX.find (t);
        PerfX x = it != perfX.end() ? it->second : perfXDef();
        if (cmMark[0]) std::memcpy (x.mf, now.mf, sizeof x.mf);
        if (cmMark[1]) { std::memcpy (x.hf, now.hf, sizeof x.hf); std::memcpy (x.hg, now.hg, sizeof x.hg); std::memcpy (x.lf, now.lf, sizeof x.lf); std::memcpy (x.lg, now.lg, sizeof x.lg); }
        perfX[t] = x;
    }
}

std::string Ui::sysText() const
{
    std::string t;
    auto put = [&] (const char* k, int v) { t += k; t += '='; t += std::to_string (v); t += ';'; };
    put ("freq", sys.freq); put ("tune", sys.tune); put ("level", sys.level); put ("lcd", sys.lcd); put ("outMode", sys.outMode); put ("assign", sys.assign);
    put ("booster", sys.booster); put ("timeDisp", sys.timeDisp); put ("recover", sys.recover); put ("contPan", sys.contPan); put ("analogMon", sys.analogMon);
    for (int i = 0; i < 4; ++i) { put (("pvNote" + std::to_string (i)).c_str(), sys.pvNote[i]); put (("pvVel" + std::to_string (i)).c_str(), sys.pvVel[i]); }
    put ("pvMode", sys.pvMode); put ("controller", sys.controller); put ("ctrlSet", sys.ctrlSet); put ("ctlCh", sys.ctlCh); put ("ctlMode", sys.ctlMode); put ("thru", sys.thru);
    put ("devId", sys.devId); put ("exRx", sys.exRx); put ("interval", sys.interval); put ("srcSmp", sys.srcSmp);
    for (int i = 0; i < 8; ++i) for (int k = 0; k < 4; ++k) put (("eqCc" + std::to_string (i * 4 + k)).c_str(), sys.eqCc[i][k]);
    for (size_t i = 0; i < jumpList.size(); ++i)                                                  // Jump list (registered with Mark)
    { int k = -1; const auto& pg = pages(); for (size_t q = 0; q < pg.size(); ++q) if (jumpList[i].second == pg[q].id) k = (int) q; put (("jump" + std::to_string (i)).c_str(), k); put (("jumpStar" + std::to_string (i)).c_str(), ! jumpList[i].first.empty() && jumpList[i].first[0] == '*'); }
    put ("scsiId", sys.scsiId); put ("initDrive", sys.initDrive); put ("initVol", sys.initVol); put ("bootDrive", sys.bootDrive); put ("fastDel", sys.fastDel); put ("overwrite", sys.overwrite); put ("cdp", sys.cdp);
    return t;
}

bool Ui::sysFromText (const std::string& t)
{
    if (t.empty()) return false;
    std::map<std::string, int> m;
    size_t a = 0;
    while (a < t.size()) { const size_t e = t.find ('=', a), z = t.find (';', a); if (e == std::string::npos || z == std::string::npos || e > z) break; m[t.substr (a, e - a)] = std::atoi (t.substr (e + 1, z - e - 1).c_str()); a = z + 1; }
    auto get = [&] (const std::string& k, int& v) { auto it = m.find (k); if (it != m.end()) v = it->second; };
    get ("freq", sys.freq); get ("tune", sys.tune); get ("level", sys.level); get ("lcd", sys.lcd); get ("outMode", sys.outMode); get ("assign", sys.assign);
    get ("booster", sys.booster); get ("timeDisp", sys.timeDisp); get ("recover", sys.recover); get ("contPan", sys.contPan); get ("analogMon", sys.analogMon);
    for (int i = 0; i < 4; ++i) { get ("pvNote" + std::to_string (i), sys.pvNote[i]); get ("pvVel" + std::to_string (i), sys.pvVel[i]); }
    get ("pvMode", sys.pvMode); get ("controller", sys.controller); get ("ctrlSet", sys.ctrlSet); get ("ctlCh", sys.ctlCh); get ("ctlMode", sys.ctlMode); get ("thru", sys.thru);
    get ("devId", sys.devId); get ("exRx", sys.exRx); get ("interval", sys.interval); get ("srcSmp", sys.srcSmp);
    for (int i = 0; i < 8; ++i) for (int k = 0; k < 4; ++k) get ("eqCc" + std::to_string (i * 4 + k), sys.eqCc[i][k]);
    for (size_t i = 0; i < jumpList.size(); ++i)
    {
        int k = -1, st = 0; get ("jump" + std::to_string (i), k); get ("jumpStar" + std::to_string (i), st);
        const auto& pg = pages();
        if (k < 0 || k >= (int) pg.size() || jumpList[i].second == pg[(size_t) k].id) continue;
        std::string nm; for (const auto& j : jumpItems()) if (pg[(size_t) k].id == std::string (j.second)) nm = j.first;
        if (nm.empty()) nm = std::string (st ? "*" : "") + pg[(size_t) k].title;
        jumpList[i] = { nm, pg[(size_t) k].id };
    }
    get ("scsiId", sys.scsiId); get ("initDrive", sys.initDrive); get ("initVol", sys.initVol); get ("bootDrive", sys.bootDrive); get ("fastDel", sys.fastDel); get ("overwrite", sys.overwrite); get ("cdp", sys.cdp);
    return true;
}

void Ui::selectPerf (int i)
{
    const auto& v = mem();
    const int n = (int) v.perfMaps.size();
    if (n == 0) return;
    i = std::max (0, std::min (n - 1, i));
    if (onMidi) for (int p = 0; p < 16; ++p) if (part[p].patch >= 0) { const uint8_t m[3] = { (uint8_t) (0xb0 | (part[p].ch - 1)), 123, 0 }; emitMidi (m, 3); }     // old notes stop
    if (i != curPerf) { perfX[curPerf] = perfXNow(); auto it = perfX.find (i); if (it != perfX.end()) perfXSet (it->second, true, true); else perfXSet (perfXDef(), true, true); }   // MIDI Filter / EQ of the performance
    curPerf = i;
    const auto& m = v.perfMaps[(size_t) i];
    for (int p = 0; p < 16; ++p) { part[p] = PartSt(); part[p].patch = m.patch[p]; part[p].ch = std::max (1, m.chan[p]); cuOff[p] = m.chan[p] == 0; part[p].lev = m.level[p]; }
    sendAllParts(); publishParts();
}

bool Ui::partsOn() const { return ! splitDemo; }       // Play page: the parts can be edited with or without a disk (without: channel n, Off, 127, 0, A)
int Ui::playCount() const { return (partOk() && ! splitDemo && mem().hasMap) ? 16 : 0; }
std::string Ui::playName (int part) const        // patch name of a part, "" = Off
{
    const auto& v = mem();
    const int pi = part >= 0 && part < 16 ? Ui::part[part].patch : -1;
    return pi >= 0 && pi < (int) v.patchNames.size() ? v.patchNames[(size_t) pi] : "";
}
// red round dot = glyph 0xc2 of the ROM font (4 x 4 pixels, round), used on Perform Play (note active) and Channel Converter
static void redDot (Screen& s, int cell, int row) { s.text (row, cell, "\xc2", Red); }

int Ui::kbCh() const { return partsOn() ? part[selPart >= 0 ? selPart : 0].ch - 1 : 0; }
int Ui::playChan (int p) const { return p >= 0 && p < 16 ? part[p].ch : p + 1; }
std::string Ui::chanStr (int p) const { return p >= 0 && p < 32 && cuOff[p] ? std::string ("--") : std::to_string (playChan (p)); }      // MIDI Ch Off (performance level bit 7 = 0, MIDI Impl. Table 2): "--" as on Channel Conv (GUESS for Perform Play)

int Ui::partField (int x) const
{
    const int c = x / kCellW;
    if (c >= 3 && c <= 4) return 0;
    if (c >= 5 && c < 24) return 1;
    if (c >= 26 && c <= 28) return 2;
    if (c >= 31 && c <= 33) return 3;
    if (c >= 37 && c <= 38) return 4;
    return -1;
}

bool Ui::editPart (int p, int field, int dir)
{
    if (p < 0 || p >= 16 || ! partsOn()) return false;
    auto& q = part[p];
    const int nP = floppy.ok || memLoaded ? (int) mem().patchNames.size() : 0;          // no disk: only channel/Lev/Pan/Out
    const PartSt old = q;
    auto clamp = [] (int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; };
    bool offCh = false;
    if (field == 0)                                                                        // below Ch 1 = Off (MIDI Impl. Table 2: MIDI ch Off / On)
    {
        if (cuOff[p]) { if (dir > 0) { cuOff[p] = false; q.ch = 1; offCh = true; } }
        else if (q.ch + dir < 1) { cuOff[p] = true; offCh = true; }
        else q.ch = clamp (q.ch + dir, 1, 16);
    }
    else if (field == 1) q.patch = clamp (q.patch + dir, -1, nP - 1);                      // below the first patch = Off
    else if (field == 2) q.lev = clamp (q.lev + dir, 0, 127);
    else if (field == 3) q.pan = clamp (q.pan + dir, -32, 32);
    else if (field == 4) q.out = clamp (q.out + dir, 0, 11);
    if (q.ch != old.ch && old.patch >= 0 && onMidi)                                        // the old channel stops sounding, the new one gets the patch
    { const uint8_t m[3] = { (uint8_t) (0xb0 | (old.ch - 1)), 123, 0 }; emitMidi (m, 3); }
    if (onMidi)
    {
        const int c = q.ch - 1;
        if ((q.ch != old.ch || q.patch != old.patch) && q.patch >= 0) { const uint8_t m[2] = { (uint8_t) (0xc0 | c), (uint8_t) pcOf (q.patch) }; emitMidi (m, 2); }
        if (q.ch != old.ch || q.lev != old.lev) { const uint8_t m[3] = { (uint8_t) (0xb0 | c), 7, (uint8_t) q.lev }; emitMidi (m, 3); }
        if (q.ch != old.ch || q.pan != old.pan) { const uint8_t m[3] = { (uint8_t) (0xb0 | c), 10, (uint8_t) std::min (127, 64 + 2 * q.pan) }; emitMidi (m, 3); }
    }
    const bool ch = offCh || q.ch != old.ch || q.patch != old.patch || q.lev != old.lev || q.pan != old.pan || q.out != old.out;
    if (ch) publishParts();
    return ch;
}

void Ui::publishParts()
{
    if (! onParts) return;
    PartCfg c[16];
    int mk = -1, mi = -1; monitorOf (mk, mi);
    lastMon[0] = mk; lastMon[1] = mi;
    if (mk >= 0)                                                                                 // user rule 16.12.: what is shown is heard, whatever Play Performance says
    {
        for (int p = 0; p < 16; ++p) c[p] = PartCfg();
        c[0].omni = true; c[0].lev = 127; c[0].pan = 0;
        if (mk == 1) { c[0].patch = mi; c[0].out = -1; }                                         // Patch pages: the patch (its level / pan / output)
        else if (mk == 2) { c[0].partial = mi; c[0].out = 12; }                                  // Partial pages: the partial on all keys (its output)
        else { c[0].sample = mi; c[0].out = 12; }                                                // Sample pages: the sample (original key, plain envelope GUESS)
        onParts (c);
        return;
    }
    for (int p = 0; p < 16; ++p)
    {
        c[p].patch = playCount() > 0 && ! cuOff[p] ? part[p].patch : -1; c[p].ch = part[p].ch; c[p].lev = part[p].lev; c[p].pan = part[p].pan; c[p].out = part[p].out; c[p].mute = smEff (p);
        c[p].lo = ppLP[p]; c[p].hi = ppUP[p]; c[p].lw = ppLW[p]; c[p].uw = ppUW[p];                         // key range / fade widths (Perform Play page 6)
        lastRange[p][0] = ppLP[p]; lastRange[p][1] = ppUP[p]; lastRange[p][2] = ppLW[p]; lastRange[p][3] = ppUW[p];
    }
    onParts (c);
}

void Ui::syncEngine() const
{
    Globals gl; std::memset (static_cast<void*> (&gl), 0, sizeof gl);                             // padding bytes zero: memcmp below compares only the values
    gl.tune = sys.tune; gl.level = sys.level; gl.eqOn = ! eqpBypass;
    for (int e = 0; e < 8; ++e) { gl.eqHf[e] = kEqHfHz[std::max (0, std::min (24, eqHf[e]))]; gl.eqHg[e] = (float) eqHg[e]; gl.eqLf[e] = (float) kEqLfHz[std::max (0, std::min (24, eqLf[e]))]; gl.eqLg[e] = (float) eqLg[e]; }
    for (int r = 0; r < 9; ++r) for (int c = 0; c < 16; ++c) gl.mf[r][c] = mfv[r][c];
    if (onGlobals && (! globSent || std::memcmp (&gl, &lastGlob, sizeof gl) != 0)) { lastGlob = gl; globSent = true; onGlobals (gl); }
    bool rc = false;
    for (int p = 0; p < 16 && ! rc; ++p) rc = lastRange[p][0] != ppLP[p] || lastRange[p][1] != ppUP[p] || lastRange[p][2] != ppLW[p] || lastRange[p][3] != ppUW[p];
    int mk = -1, mi = -1; monitorOf (mk, mi);
    if (rc || mk != lastMon[0] || mi != lastMon[1]) const_cast<Ui*> (this)->publishParts();     // page group or shown patch / partial / sample changed
}

// what is shown and has to sound (user rule 16.12.): 1 = patch, 2 = partial, 3 = sample of the Patch / Partial / Sample pages; -1 = the performance
void Ui::monitorOf (int& kind, int& idx) const
{
    kind = -1; idx = -1;
    if (! memLoaded) return;
    int tab = 0; for (const auto& p : pages()) if (pageId == p.id) tab = p.tab;
    const auto& v = mem();
    if (tab == 1 && curPatch >= 0 && curPatch < (int) v.patchKey.size()) { kind = 1; idx = curPatch; }
    else if (tab == 2 && curPartial >= 0 && curPartial < (int) v.partials.size()) { kind = 2; idx = curPartial; }
    else if (tab == 3) { const int s = loopSample(); if (s >= 0 && s < (int) v.samples.size()) { kind = 3; idx = s; } }
}

bool Ui::smEff (int p) const
{
    bool any = false; for (int i = 0; i < 32; ++i) any = any || smSolo[i];
    return p >= 0 && p < 32 && (smMute[p] || (any && ! smSolo[p]));
}

void Ui::smSet (int item, int how)
{
    if (item >= 0 && item < 64) { bool& b = (item & 1) ? smMute[item >> 1] : smSolo[item >> 1]; b = how == 0 ? ! b : how > 0; }
    else if (item >= 64 && item < 68) { bool all = true; for (int i = 0; i < 8; ++i) all = all && smMute[(item - 64) * 8 + i]; for (int i = 0; i < 8; ++i) smMute[(item - 64) * 8 + i] = ! all; }       // All up: Mute of the 8 parts of the column; a second click clears them again (photo)
    publishParts();
}

// cells of the dialog: column block b (parts 8b+1 - 8b+8) starts at cell 4 + 8b: number (2), ":" , dot, S, dot, M; rows 12 - 19
int Ui::pmPartAt (int x, int y) const                // rows 13 - 20, same four blocks as Sol/Mut: number, ":", program number
{
    const int r = y / kCellH - 13; if (r < 0 || r > 7) return -1;
    for (int b = 0; b < 4; ++b) { const int c0 = 4 + 8 * b; if (x >= c0 * kCellW && x < (c0 + 7) * kCellW) return b * 8 + r; }
    return -1;
}

int Ui::smPartAt (int x, int y) const
{
    const int r = y / kCellH - 12; if (r < 0 || r > 7) return -1;
    for (int b = 0; b < 4; ++b) { const int c0 = 4 + 8 * b; if (x >= (c0 + 3) * kCellW && x < (c0 + 7) * kCellW) return b * 8 + r; }      // switch = dot + letter
    return -1;
}

void Ui::sendAllParts()
{
    if (! onMidi || playCount() == 0) return;
    for (int p = 0; p < 16; ++p)
    {
        const auto& q = part[p];
        if (q.patch < 0) continue;
        const int c = q.ch - 1;
        { const uint8_t m[2] = { (uint8_t) (0xc0 | c), (uint8_t) pcOf (q.patch) }; emitMidi (m, 2); }
        { const uint8_t m[3] = { (uint8_t) (0xb0 | c), 7, (uint8_t) q.lev }; emitMidi (m, 3); }
        { const uint8_t m[3] = { (uint8_t) (0xb0 | c), 10, (uint8_t) std::min (127, 64 + 2 * q.pan) }; emitMidi (m, 3); }
    }
}

// Sample number "[ 36]": long numbers (3 digits) work in pairs of digits from the right like the loop values (36 | 1 = +/-1 | +/-100)
bool Ui::smpNumGroup (int x, int y, int& col0, int& n, long& step) const
{
    if (! onSampName (x, y) || x < 2 * kCellW || x >= 5 * kCellW) return false;
    const int cur = smpTarget < 0 ? freeSlotIdx() : smpTarget;
    const int nd = (int) std::to_string (cur + 1).size();
    if (nd <= 2 && x >= 3 * kCellW) return false;                                                       // the units / tens: the whole number as before
    const int i = std::max (0, std::min (2, 4 - x / kCellW));                                           // user 14.12. 09:49: the hundreds place can be chosen also for a shorter number (blank, lit white)
    const int g = i / 2;
    col0 = 4 - (g * 2 + std::min (2, 3 - g * 2) - 1); n = std::min (2, 3 - g * 2);
    step = 1; for (int k = 0; k < g; ++k) step *= 100;
    return true;
}

bool Ui::atnOnMode (int x, int y) const { return pageId == "AutoTrunNorm" && overlay == Overlay::None && y >= 4 * kCellH && y < 5 * kCellH && x >= 16 && x < 400; }
bool Ui::atnOnFade (int x, int y) const { return pageId == "AutoTrunNorm" && overlay == Overlay::None && y >= 4 * kCellH && y < 5 * kCellH && x >= 496; }
bool Ui::atnOnRow (int x, int y) const { return pageId == "AutoTrunNorm" && overlay == Overlay::None && y >= 7 * kCellH && y < 23 * kCellH && x >= 9 * kCellW && x < 26 * kCellW && slotFilled (atnTop + y / kCellH - 7); }
// Auto Truncate / Normalize (manual Adv. 3-50): Truncate deletes the data before the Start Point and after the Release Loop End; Normalize expands to full 16 bit;
// Fade On: a OneShot sample gets a fixed fade at the end (length GUESS: 256 words). A marked half of a stereo pair marks the other half. No Recover (manual).
void Ui::atnRun()
{
    if (! (memLoaded || floppy.ok)) return;
    if (! memLoaded) { memVol = floppy.volumes[0]; memLoaded = true; }
    auto& v = memVol;
    std::vector<int> list;
    for (int k = 0; k < (int) v.samples.size() && k < 512; ++k)
        if (atnMarks[(size_t) k] || (k > 0 && atnMarks[(size_t) k - 1] && smtIsPair (k - 1)) || (k + 1 < (int) v.samples.size() && atnMarks[(size_t) k + 1] && smtIsPair (k))) list.push_back (k);
    for (int k : list)
    {
        auto& sm = v.samples[(size_t) k];
        if (sm.pcm.size() < 8) continue;
        if (atnMode != 2)                                                                                // Tr/Nm, Trun
        {
            const long n = (long) sm.pcm.size(), a = std::max (0L, std::min (n - 1, sm.startW)), b = std::max (a, std::min (n - 1, sm.relE < 0 ? n - 1 : sm.relE));
            if (a > 0 || b < n - 1)
            {
                sm.pcm = std::vector<int16_t> (sm.pcm.begin() + a, sm.pcm.begin() + b + 1);
                const double f = (double) sm.pcm.size() / (double) std::max (1L, n);
                sm.sec *= f; sm.words = (long) sm.pcm.size();
                auto sh = [&] (long& w) { w = std::max (0L, std::min (sm.words - 1, w - a)); };
                sh (sm.susS); sh (sm.susE); sh (sm.relS); sm.startW = 0; sm.relE = sm.words - 1; sm.loopStartW = sm.susS; sm.loopEndW = sm.susE;
                sm.blocks = (int) ((sm.words + kBlockWords - 1) / kBlockWords); sm.haveBlocks = sm.blocks;
            }
        }
        if (atnMode != 1)                                                                                // Tr/Nm, Norm
        {
            int pk = 0; for (int16_t x : sm.pcm) pk = std::max (pk, std::abs ((int) x));
            if (pk > 0 && pk < 32767) { const double g = 32767.0 / pk; for (auto& x : sm.pcm) x = (int16_t) std::max (-32768L, std::min (32767L, std::lround (x * g))); }
        }
        if (atnFade && sm.loopMode == 2)                                                                 // OneShot: fade at the end
        {
            const long n = (long) sm.pcm.size(), len = std::min (256L, n);
            for (long i = 0; i < len; ++i) sm.pcm[(size_t) (n - len + i)] = (int16_t) std::lround (sm.pcm[(size_t) (n - len + i)] * (double) (len - 1 - i) / (double) len);
        }
    }
    v.usedSec = 0; for (const auto& sm : v.samples) v.usedSec += sm.sec;
    if (onSound) onSound (std::make_shared<const DiskVolume> (v));
}

void Ui::atnStep (int dir, bool fade) { atnSt = 0; if (fade) atnFade = ! atnFade; else atnMode = std::max (0, std::min (2, atnMode + (dir < 0 ? -1 : 1))); }

// Time Stretch: digit group of the From / To value under the pointer (photo f27fb15c: the two last digits of "12259" inverse); groups of 2 digits from the right, step 1 / 100 / 10000
bool Ui::tsGroup (int x, int y, int& row, int& col0, int& n, long& step) const
{
    if (pageId != "TimeStretch" || tsSearch || overlay != Overlay::None || loopSample() < 0 || y < 7 * kCellH || y >= 9 * kCellH || x < 13 * kCellW || x >= 19 * kCellW) return false;
    row = y / kCellH;
    const int i = std::max (0, std::min (5, 18 - x / kCellW)), g = i / 2;                              // user 14.12. 09:49 + captures 09:45: every digit pair of the field (cols 13-18) can be chosen, also above the number (blank, lit white)
    n = 2; col0 = 18 - (g * 2 + 1);
    step = 1; for (int k = 0; k < g; ++k) step *= 100;
    return true;
}

void Ui::tsStep (int row, int dir, long step)
{
    const int q = loopSample(); if (q < 0) return;
    const auto& sm = mem().samples[(size_t) q];
    wS() = row == 7 ? 0 : 1;
    if (row == 7) wF() = std::max (0L, std::min (wF() + dir * step, (wT() >= 0 ? wT() : sm.susE) - 1));
    else wT() = std::max (wF() + 1, std::min (sm.words, (wT() >= 0 ? wT() : sm.susE) + dir * step));
}

// Truncate: rows 7-10 = From, From-Fade, To, To-Fade (photos 5af9e451, e2f74a95): digit pairs from the right like Time Stretch, hover pair inverse
bool Ui::trGroup (int x, int y, int& row, int& col0, int& n, long& step) const
{
    const bool cs = pageId == "CutSplice", bc = pageId == "BitConvert";
    if ((pageId != "Truncate" && pageId != "AreaErase" && ! cs && ! bc) || overlay != Overlay::None || loopSample() < 0 || tsSearch || (cs ? csSearch : bc ? bcSearch : trSearch) || y < 7 * kCellH || y >= (bc ? 9 : cs ? 10 : 11) * kCellH || x < 4 * kCellW || x >= 28 * kCellW) return false;
    const auto& sm = mem().samples[(size_t) loopSample()];
    row = y / kCellH;
    if (x < 22 * kCellW) { col0 = 4; n = 18; step = 1; return true; }                                   // captures 14.12. 08:16 / 08:25: the whole label bar (cols 4-21) is lit white, Dec / Inc
    (void) sm;
    const int i = std::max (0, std::min (5, 27 - x / kCellW)), g = i / 2;                              // captures 14.12. 09:45: pairs 26-27, 24-25, 22-23 also above the number (blank, lit white)
    n = 2; col0 = 27 - (g * 2 + 1);
    step = 1; for (int k = 0; k < g; ++k) step *= 100;
    return true;
}

void Ui::trStep (int row, int dir, long step)
{
    const int q = loopSample(); if (q < 0) return;
    const auto& sm = mem().samples[(size_t) q];
    if (pageId == "BitConvert")                                                                       // From / To of Bit Convert (user 14.12.: did not work)
    {
        const long bto = bcTo >= 0 ? bcTo : sm.susE;
        if (row == 7) { bcSel = 0; bcFrom = std::max (0L, std::min (bcFrom + dir * step, bto - 1)); }
        else { bcSel = 1; bcTo = std::max (bcFrom + 1, std::min ((long) sm.pcm.size(), bto + dir * step)); }
        return;
    }
    if (pageId == "CutSplice")
    {
        const long cto = csTo >= 0 ? csTo : sm.susE;
        if (row == 7) { csSel = 0; csFrom = std::max (0L, std::min (csFrom + dir * step, cto - 1)); }
        else if (row == 8) { csSel = 1; csTo = std::max (csFrom + 1, std::min (sm.words, cto + dir * step)); }
        else csFade = std::max (0L, std::min (csFade + dir * step, (csTo >= 0 ? csTo : sm.susE) - csFrom));
        return;
    }
    const long to = trTo >= 0 ? trTo : sm.susE;
    if (row <= 8) trSel = 0; else trSel = 1;
    if (row == 7) trFrom = std::max (0L, std::min (trFrom + dir * step, to - 1));
    else if (row == 9) trTo = std::max (trFrom + 1, std::min (sm.words, to + dir * step));
    else if (row == 8) trFF = std::max (0L, std::min (trFF + dir * step, to - trFrom));
    else trTF = std::max (0L, std::min (trTF + dir * step, to - trFrom));
    trFF = std::min (trFF, std::max (0L, (trTo >= 0 ? trTo : sm.susE) - trFrom)); trTF = std::min (trTF, std::max (0L, (trTo >= 0 ? trTo : sm.susE) - trFrom));
}

bool Ui::onTrDetail (int x, int y) const { return (pageId == "Truncate" || pageId == "AreaErase") && overlay == Overlay::None && ! trSearch && trCur >= 0 && x >= 48 && x < 475 && y >= 159 && y < 190; }

// Bit Convert rows (photo 4bd2e4eb): 1 From, 2 To (digit editing: open), 3 Bit (Off, 1-15 bit), 4 Skip Address (Off, 2-32 step); manual p.3-56
int Ui::bcField (int x, int y) const
{
    if (pageId != "BitConvert" || overlay != Overlay::None || loopSample() < 0 || bcSearch) return 0;
    const int r = y / kCellH, c = x / kCellW;
    if (c < 4 || c > 27) return 0;
    return r == 10 ? 3 : r == 11 ? 4 : 0;
}

void Ui::bcStep (int id, int dir)
{
    if (id == 3) bcBit = std::max (0, std::min (15, bcBit + dir));
    else bcSkip = std::max (0, std::min (32, bcSkip == 0 && dir > 0 ? 2 : (bcSkip == 2 && dir < 0 ? 0 : bcSkip + dir)));
}

// Rate Convert rows (photo 1e1dc3cc): 1 new rate, 2 Coarse, 3 Fine; Length is derived
static const int kRcOrder[8] = { 0, 1, 6, 4, 2, 3, 7, 5 };                                                             // fcode of 48, 44.1, 32, 30, 24, 22.05, 16, 15 kHz
int Ui::rcField (int x, int y) const
{
    if (pageId != "RateConvert" || overlay != Overlay::None || loopSample() < 0) return 0;
    const int r = y / kCellH, c = x / kCellW;
    return (r >= 7 && r <= 9 && c >= 2 && c <= 39) ? r - 6 : 0;
}

void Ui::rcStep (int id, int dir)                                                                                       // ranges from the manual p.3-55: Coarse +-48, Fine +-50
{
    const auto& sm = mem().samples[(size_t) loopSample()];
    if (id == 1)
    {
        int cur = rcNew < 0 ? sm.fcode & 7 : rcNew, pos = 0;
        for (int i = 0; i < 8; ++i) if (kRcOrder[i] == cur) pos = i;
        rcNew = kRcOrder[std::max (0, std::min (7, pos - dir))];                                                       // Inc = higher rate
    }
    else if (id == 2) rcCoarse = std::max (-48, std::min (48, rcCoarse + dir));
    else rcFine = std::max (-50, std::min (50, rcFine + dir));
}

// Comp/Expand graph (photo cbc03332): both anchor points are dragged with the mouse, the line turns red meanwhile.
// node 1 = threshold corner, node 2 = end of the compressed slope (x = 1, or the top edge when the slope leaves the box)
static void ceNodes (int thr, int ratio, int& x1, int& y1, int& x2, int& y2)
{
    const double T = thr / 100.0, R = ratio / 100.0;
    const double xb = R > 0.0 ? std::min (1.0, T + (1.0 - T) / R) : 1.0, yb = std::min (1.0, T + (xb - T) * R);
    x1 = 508 + (int) std::lround (T * 96); y1 = 177 - (int) std::lround (T * 47);
    x2 = 508 + (int) std::lround (xb * 96); y2 = 177 - (int) std::lround (yb * 47);
}

int Ui::ceHit (int x, int y) const
{
    if (pageId != "CompExpand" || overlay != Overlay::None || loopSample() < 0) return 0;
    int x1, y1, x2, y2; ceNodes (ceThr, ceRatio, x1, y1, x2, y2);
    const int d1 = std::abs (x - x1) + std::abs (y - y1), d2 = std::abs (x - x2) + std::abs (y - y2);
    if (std::min (d1, d2) > 10) return 0;
    return d2 < d1 ? 2 : 1;
}

void Ui::ceDragTo (int x, int y)
{
    const double gx = std::max (0.0, std::min (1.0, (x - 508) / 96.0)), gy = std::max (0.0, std::min (1.0, (177 - y) / 47.0));
    if (ceDrag == 1) ceThr = (int) std::lround (gx * 100.0);
    else { const double T = ceThr / 100.0, dx = std::max (0.02, gx - T); ceRatio = std::max (0, std::min (1000, (int) std::lround (100.0 * (gy - T) / dx))); }
}

// Comp/Expand rows (photo c2a3cef9): the whole row cols 4-35 is the field, 1 Threshold, 2 Ratio, 3 Level, 4 Attack, 5 Release, 6 Normalize
int Ui::ceField (int x, int y) const
{
    if (pageId != "CompExpand" || overlay != Overlay::None || loopSample() < 0) return 0;
    const int r = y / kCellH, c = x / kCellW;
    return (r >= 7 && r <= 12 && c >= 4 && c <= 35) ? r - 6 : 0;
}

void Ui::ceStep (int id, int dir)                                                                                           // ranges from the manual p.3-53 (defaults GUESSED)
{
    if (id == 1) ceThr = std::max (0, std::min (100, ceThr + dir));
    else if (id == 2) ceRatio = std::max (0, std::min (1000, ceRatio + dir));
    else if (id == 3) ceLevel = std::max (0, std::min (1000, ceLevel + dir));
    else if (id == 4) ceAtk = std::max (0, std::min (127, ceAtk + dir));
    else if (id == 5) ceRel = std::max (0, std::min (127, ceRel + dir));
    else ceNorm = ! ceNorm;
}

// Digital Filter rows (photos 5a9b3a88, e2e4d40b): the whole row cols 4-35 is the field, 1 Filter Mode, 2 CutOff Freq, 3 Resonance, 4 Level
int Ui::dfField (int x, int y) const
{
    if (pageId != "DigitalFilter" || overlay != Overlay::None || loopSample() < 0) return 0;
    const int r = y / kCellH, c = x / kCellW;
    return (r >= 7 && r <= 10 && c >= 4 && c <= 35) ? r - 6 : 0;
}

void Ui::dfStep (int id, int dir)                                                                                           // ranges GUESSED (photo: LPF / 10.0 / 0 / 127)
{
    if (id == 1) dfMode = (dfMode + (dir > 0 ? 1 : 3)) % 4;
    else if (id == 2) dfCut = std::max (dfMode == 1 ? 0 : 1, std::min (100, dfCut + dir));                                              // manual: [D.C cut] (HPF only), 0.1 - 10.0
    else if (id == 3) dfRes = std::max (0, std::min (127, dfRes + dir));
    else dfLevel = std::max (0, std::min (127, dfLevel + dir));
}

// Zoom Y value (Max or 1..5), main page row 19 cols 35-37 / Search row 23 cols 22-24 (photos 045c966c..c5f54258: the value gets a white bar)
// edit points [From] / [To] (manual OP-760-1 p.4-7 / 4-9): left click = the point takes the value of the Current Point (red line),
// right click = the Current Point goes to the point; that point is shown in red, as a green line in graphic C, with value and D on the right
int Ui::tsPointAt (int x, int y) const
{
    if (! tsLike() || overlay != Overlay::None || tsSt != 0 || loopSample() < 0) return -1;
    const int r = y / kCellH, c = x / kCellW;
    if (pageId != "TimeStretch" && ! tsSearch)                                                     // the other wave pages: arrow + label From (row 7) / To (row 9 Truncate / Area Erase, row 8 Cut & Splice / Bit Convert), Rule 4
    {
        return -1;                                                                                  // captures 14.12. 08:16 / 08:25: there the label row is a Dec / Inc bar (trGroup), no Set / Sel
    }
    if (tsSearch) { if (r == 13 && c >= 5 && c <= 8) return 0; if (r == 13 && c >= 12 && c <= 15) return 1; return -1; }       // fields: From cols 5-8, To cols 12-15 (captures 12.12. 14:03 / 14:04)       // "[ From  To ]" line of the enlarged view
    if (r == 7 && c >= 1 && c <= 5) return 0; if (r == 8 && c >= 1 && c <= 3) return 1; return -1;                            // Param page: arrow + label (Rule 4)
}

void Ui::tsPointClick (int w, int dir)
{
    const auto& sm = mem().samples[(size_t) loopSample()]; const long n = std::max (1L, (long) sm.pcm.size());
    if (dir <= 0) { if (tsTime >= 0) { const long v = std::max (0L, std::min (n - 1, tsTime)); if (w == 0) wF() = v; else wT() = v; } wS() = w; return; }      // left: point = Current Point; the point becomes the edited one (red label; user 14.12.: From / To did nothing without a red line)
    const long v = w == 0 ? wF() : (wT() >= 0 ? wT() : sm.susE);
    tsTime = std::max (0L, std::min (n - 1, v)); wS() = w;                                                                         // right: Current Point = point, the point becomes the selected one (red, green line)
}

bool Ui::tsLAt (int x, int y) const                                            // L (On / Off): only with [ Fast] (captures 12.12. 13:14 Norm1 "L:---", 13:29 / 13:33 Fast "L:On" / "L:Off"; click toggles, user 12.12.)
{
    if (! tsLike() || overlay != Overlay::None || ! tsZoomOn || tsSt != 0 || opNorm || loopSample() < 0) return false;
    const int r = y / kCellH, c = x / kCellW;
    return tsSearch ? (r == 23 && c >= 26 && c <= 30) : (r == 20 && c >= 33 && c <= 37);
}

bool Ui::tsYAt (int x, int y) const
{
    if (! tsLike() || overlay != Overlay::None || ! tsZoomOn || tsSt != 0) return false;
    const int r = y / kCellH, c = x / kCellW;
    return tsSearch ? (r == 23 && c >= 22 && c <= 24) : (r == 19 && c >= 35 && c <= 37);
}

// Digital Filter run: filters the whole sample into dfOut; dfOvf = the result (times Level) exceeds 16 bit -> "LEVEL OVERFLOW" dialog (photo c096ee52; the rule and the filter maths are GUESSED)
void Ui::dfStart()
{
    const int q = loopSample(); if (q < 0) return;
    const auto& sm = mem().samples[(size_t) q];
    static const double kRate[8] = { 48000, 44100, 24000, 22050, 30000, 15000, 32000, 16000 };
    const double fs = kRate[sm.fcode & 7], gain = dfLevel / 127.0;
    std::vector<double> y (sm.pcm.size());
    if (dfMode >= 2)                                                                                                        // +Emphasis: y = x + (x - x[n-1]);  -Emphasis: leaky average
    {
        double prev = 0, yp = 0;
        for (size_t i = 0; i < y.size(); ++i) { const double x = sm.pcm[i]; if (dfMode == 2) y[i] = x + (x - prev); else { yp = 0.5 * x + 0.5 * yp; y[i] = yp; } prev = x; }
    }
    else if (dfMode == 1 && dfCut == 0)                                                                                     // D.C cut
    {
        double px = 0, py = 0; for (size_t i = 0; i < y.size(); ++i) { const double x = sm.pcm[i]; py = x - px + 0.995 * py; px = x; y[i] = py; }
    }
    else
    {
        const double fc = std::min (0.499 * fs, std::max (20.0, (dfCut / 10.0) * fs / 2.0)), w = 2.0 * 3.14159265358979 * fc / fs;
        const double Q = 0.707 + dfRes / 127.0 * 9.0, al = std::sin (w) / (2.0 * Q), c = std::cos (w);
        double b0, b1, b2; const double a0 = 1 + al, a1 = -2 * c, a2 = 1 - al;
        if (dfMode == 0) { b0 = (1 - c) / 2; b1 = 1 - c; b2 = (1 - c) / 2; } else { b0 = (1 + c) / 2; b1 = -(1 + c); b2 = (1 + c) / 2; }
        double x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        for (size_t i = 0; i < y.size(); ++i) { const double x = sm.pcm[i]; const double o = (b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2) / a0; x2 = x1; x1 = x; y2 = y1; y1 = o; y[i] = o; }
    }
    dfOut.assign (y.size(), 0); dfOvf = false;
    for (size_t i = 0; i < y.size(); ++i) { const double v = y[i] * gain; if (std::fabs (v) > 32767.0) dfOvf = true; dfOut[i] = (int16_t) std::max (-32768.0, std::min (32767.0, v)); }
}

// Zoom Y order of the OS table (0xb... "1 2 3 4 5 Max"): Dec/Inc runs 1..5, Max (Max is the last entry)
void Ui::tsYStep (int dir)
{
    if (tsZoomY == 0) { if (dir < 0) tsZoomY = 5; }
    else if (dir > 0) tsZoomY = tsZoomY == 5 ? 0 : tsZoomY + 1;
    else tsZoomY = std::max (1, tsZoomY - 1);
}

// Time Stretch value fields (Ratio, Fade, Mode): 1 Ratio (row 7), 2 Fade (row 8), 3 Mode (row 9)
int Ui::tsField (int x, int y) const
{
    if (pageId != "TimeStretch" || overlay != Overlay::None || tsSearch || loopSample() < 0 || tsSt != 0) return 0;
    const int r = y / kCellH, c = x / kCellW;
    if (r == 7 && c >= 26 && c <= 38) return 1;                                                                           // the whole row is the field (photo 717f1491: bar over label and value)
    if (r == 8 && c >= 26 && c <= 38 && ! tsAuto) return 2;
    if (r == 9 && c >= 26 && c <= 38) return 3;
    return 0;
}

void Ui::tsFieldStep (int id, int dir)
{
    if (id == 1) tsRatio = std::max (25, std::min (400, tsRatio + dir));                                                     // range GUESSED (46% is in the photos)
    else if (id == 2) tsFade = std::max (20, std::min (2000, tsFade + dir));
    else if (id == 3) tsAuto = ! tsAuto;
}

// Exec: replaces From..To by a version of Ratio percent of its length. GUESSED method: whole pitch cycles are repeated / dropped (the photos show the local waveform
// unchanged after the run: detail at 1 sample per pixel equals the old sample), the length shortfall of the photo (data ends ~200 words before "End") is the same effect.
void Ui::tsRun()
{
    const int q = loopSample(); if (q < 0) return;
    recSave (q);
    auto& sm = mem().samples[(size_t) q];
    const long to = wT() >= 0 ? wT() : sm.susE, from = wF(), len = to - from, ns = len * tsRatio / 100;
    if (len <= 0 || sm.pcm.empty() || from >= (long) sm.pcm.size()) return;
    const long te = std::min<long> (to, (long) sm.pcm.size());
    // pitch period by autocorrelation (lag 40..900) on the first 4000 words of the region
    const long an = std::min<long> (4000, te - from); long P = 193; double bestc = -1e30;
    for (long lag = 40; lag <= 900 && lag + 200 < an; ++lag)
    {
        double c = 0, e = 0; for (long i = 0; i + lag < an; ++i) { c += (double) sm.pcm[(size_t) (from + i)] * sm.pcm[(size_t) (from + i + lag)]; e += (double) sm.pcm[(size_t) (from + i + lag)] * sm.pcm[(size_t) (from + i + lag)]; }
        c /= std::sqrt (e + 1.0); if (c > bestc) { bestc = c; P = lag; }
    }
    std::vector<int16_t> out (sm.pcm.begin(), sm.pcm.begin() + from);
    const long nb = ns / P;
    for (long b = 0; b < nb; ++b)
    {
        long j = (long) std::floor ((double) b * (double) len / (double) std::max (1L, nb * P));
        long src = std::min (te - P, from + j * P); if (src < from) src = from;
        for (long i = 0; i < P && src + i < te; ++i) out.push_back (sm.pcm[(size_t) (src + i)]);
    }
    out.insert (out.end(), sm.pcm.begin() + te, sm.pcm.end());
    const int oldBlocks = sm.blocks;
    const long nominal = (long) oldBlocks * 4608 - len + ns;
    sm.pcm = out;
    sm.words = (long) out.size(); sm.blocks = (int) ((nominal + 4607) / 4608);
    auto mv = [&] (long& v) { if (v >= to) v += ns - len; else if (v > from) v = from + (v - from) * ns / std::max (1L, len); };
    mv (sm.susS); mv (sm.susE); mv (sm.relS); if (sm.relE >= 0) mv (sm.relE);
    tsFreed += 0.1 * (oldBlocks - sm.blocks);
    tsFrom = 0; tsTo = -1; tsCur = -1; tsHas = false; tsTime = -1; tsZoomOn = false; tsSel = 0;
}

// Truncate Exec: keeps From..To, fade-in over From-Fade words at the start, fade-out over To-Fade words at the end (user: the quiet wave of photo 0563b531 is a truncated sample with fades; linear fades GUESSED)
void Ui::trRun()
{
    const int q = loopSample(); if (q < 0) return;
    auto& sm = mem().samples[(size_t) q];
    const long to = trTo >= 0 ? trTo : sm.susE, from = trFrom, len = to - from;
    if (len <= 0 || sm.pcm.empty() || from >= (long) sm.pcm.size()) return;
    const long te = std::min<long> (to, (long) sm.pcm.size());
    std::vector<int16_t> out (sm.pcm.begin() + from, sm.pcm.begin() + te);
    const long n = (long) out.size();
    for (long i = 0; i < std::min (trFF, n); ++i) out[(size_t) i] = (int16_t) std::lround ((double) out[(size_t) i] * (double) i / (double) trFF);
    for (long i = 0; i < std::min (trTF, n); ++i) { const long k = n - 1 - i; out[(size_t) k] = (int16_t) std::lround ((double) out[(size_t) k] * (double) i / (double) trTF); }
    const int oldBlocks = sm.blocks;
    sm.pcm = out; sm.words = n; sm.blocks = (int) ((len + 4607) / 4608);
    auto mv = [&] (long& v) { v = std::max (0L, std::min (len, v - from)); };
    mv (sm.susS); mv (sm.susE); mv (sm.relS); if (sm.relE >= 0) mv (sm.relE);
    tsFreed += 0.1 * (oldBlocks - sm.blocks);
    trFrom = 0; trTo = -1; trFF = trTF = 0; trCur = -1; trSel = 0;
}

// Area Erase Exec: From..To becomes silence; From-Fade / To-Fade = linear ramps outside the area (before From, after To) (all GUESSED, no photo of the result)
void Ui::aeRun()
{
    const int q = loopSample(); if (q < 0) return;
    auto& sm = mem().samples[(size_t) q];
    const long to = trTo >= 0 ? trTo : sm.susE, from = trFrom, n = (long) sm.pcm.size();
    if (to <= from || from >= n) return;
    for (long i = from; i < std::min (to, n); ++i) sm.pcm[(size_t) i] = 0;
    for (long i = 1; i <= trFF && from - i >= 0; ++i) sm.pcm[(size_t) (from - i)] = (int16_t) std::lround ((double) sm.pcm[(size_t) (from - i)] * (double) (i - 1) / (double) trFF);
    for (long i = 0; i < trTF && to + i < n; ++i) sm.pcm[(size_t) (to + i)] = (int16_t) std::lround ((double) sm.pcm[(size_t) (to + i)] * (double) (i + 1) / (double) (trTF + 1));
    trFrom = 0; trTo = -1; trFF = trTF = 0; trCur = -1; trSel = 0;
}

// Cut & Splice Exec: removes From..To and joins the ends (photos 6aefa461 -> 936805fc: 2421..9824 removed, End 13806 -> 6403, 3 -> 2 blocks); linear cross fade over Fade words GUESSED
void Ui::csRun()
{
    const int q = loopSample(); if (q < 0) return;
    auto& sm = mem().samples[(size_t) q];
    const long to = csTo >= 0 ? csTo : sm.susE, from = csFrom, len = to - from, n0 = (long) sm.pcm.size();
    if (len <= 0 || from >= n0) return;
    const long te = std::min (to, n0);
    std::vector<int16_t> out (sm.pcm.begin(), sm.pcm.begin() + from);
    out.insert (out.end(), sm.pcm.begin() + te, sm.pcm.end());
    for (long i = 0; i < csFade && from + i < (long) out.size() && from - 1 - i >= 0; ++i)
    {
        const double w = (double) (i + 1) / (double) (csFade + 1); const size_t a = (size_t) (from - 1 - i), b = (size_t) (from + i);
        const int16_t va = out[a], vb = out[b]; out[a] = (int16_t) std::lround (va * (1.0 - 0.5 * w) + vb * (0.5 * w)); out[b] = (int16_t) std::lround (vb * (1.0 - 0.5 * w) + va * (0.5 * w));
    }
    const int oldBlocks = sm.blocks; const long nominal = (long) oldBlocks * 4608 - len;
    sm.pcm = out; sm.words = (long) out.size(); sm.blocks = (int) ((nominal + 4607) / 4608);
    // photos 936805fc / c3bcbe0b: after Exec the loop is reset to the whole sample (From 0 = [ST&LP], End = new length - 15 = 6403); before it was Start / loop 5460..6624
    sm.susS = 0; sm.susE = std::max (0L, sm.words - 15); sm.relS = std::max (0L, sm.words - 5); if (sm.relE >= 0) sm.relE = std::max (0L, sm.words - 1);
    tsFreed += 0.1 * (oldBlocks - sm.blocks);
    csFrom = 0; csTo = -1; csFade = 0; csSel = 0;
}


// ---- generic Exec run of the Sample pages (GUESSED timing like Time Stretch: working 0.9 s, "Complete" 1.5 s) ----
bool Ui::opCant (const char* why) { dlgHead = "Can't Execute."; dlgHeadCol = 13; tsMsg = why; svSt = SvSt::CantExec; return false; }

void Ui::opStart (int kind) { opKind = kind; opSt = 1; opMs = 0; }

bool Ui::opFinish()                                                                                                     // runs the function; false = it showed a dialog instead
{
    recSave (loopSample());                                                                             // Recover: state before the command
    switch (opKind)
    {
        case 1: trRun(); return true;
        case 2: aeRun(); return true;
        case 3: csRun(); return true;
        case 4: return rcRun();
        case 5: return bcRun();
        case 6: return ceRun();
        case 7: return inRun();
        default: return true;
    }
}

// Rate Convert: resamples to the new rate (the pitch stays; Coarse / Fine shift the pitch: positive = higher = shorter, direction GUESSED), linear interpolation
bool Ui::rcRun()
{
    const int q = loopSample(); if (q < 0) return false;
    auto& sm = mem().samples[(size_t) q];
    static const double kHz[8] = { 48, 44.1, 24, 22.05, 30, 15, 32, 16 };
    const int oc = sm.fcode & 7, nc = rcNew < 0 ? oc : rcNew;
    if (nc == oc && rcCoarse == 0 && rcFine == 0) return opCant ("   No change");                                    // message GUESSED
    const double pf = std::pow (2.0, (rcCoarse + rcFine / 100.0) / 12.0), ratio = kHz[nc] / kHz[oc] / pf;
    const long n0 = (long) sm.pcm.size(), n1 = std::max (1L, (long) std::llround ((double) n0 * ratio));
    std::vector<int16_t> out ((size_t) n1);
    for (long i = 0; i < n1; ++i)
    {
        const double p = (double) i / ratio; const long a = (long) p; const double f = p - (double) a;
        const double v0 = a < n0 ? sm.pcm[(size_t) a] : 0, v1 = a + 1 < n0 ? sm.pcm[(size_t) (a + 1)] : v0;
        out[(size_t) i] = (int16_t) std::lround (v0 + (v1 - v0) * f);
    }
    const int oldBlocks = sm.blocks;
    sm.pcm = out; sm.words = n1; sm.blocks = std::max (1, (int) std::ceil ((double) oldBlocks * ratio)); sm.fcode = (sm.fcode & ~7) | nc; sm.sec /= pf;
    auto mv = [&] (long& v) { v = (long) std::llround ((double) v * ratio); };
    mv (sm.susS); mv (sm.susE); mv (sm.relS); if (sm.relE >= 0) mv (sm.relE);
    tsFreed += 0.1 * (oldBlocks - sm.blocks);
    rcNew = -1; rcCoarse = rcFine = 0;
    return true;
}

// Bit Convert: From..To is reduced to Bit bits (rounded) and / or thinned out (Skip Address: every n-th word is held); both GUESSED from the manual text
bool Ui::bcRun()
{
    const int q = loopSample(); if (q < 0) return false;
    auto& sm = mem().samples[(size_t) q];
    if (bcBit == 0 && bcSkip == 0) return opCant ("   Bit = Off");                                                     // message GUESSED
    const long to = std::min<long> (bcTo >= 0 ? bcTo : sm.susE, (long) sm.pcm.size());
    for (long i = bcFrom; i < to; ++i)
    {
        int v = bcSkip > 0 ? sm.pcm[(size_t) (bcFrom + ((i - bcFrom) / bcSkip) * bcSkip)] : sm.pcm[(size_t) i];
        if (bcBit > 0) { const int sh = 16 - bcBit, st = 1 << sh; v = (int) std::lround ((double) v / st) * st; v = std::max (-32768, std::min (32767, v)); }
        sm.pcm[(size_t) i] = (int16_t) v;
    }
    return true;
}

// Compress/Expand: static curve (slope 1 up to Threshold, then slope Ratio), Level = gain of the whole wave, Attack / Release smooth the level detector,
// Normalize On = peak to full scale; a result over 16 bit without Normalize gives the "LEVEL OVERFLOW" dialog like Digital Filter (rule GUESSED)
bool Ui::ceRun()
{
    const int q = loopSample(); if (q < 0) return false;
    auto& sm = mem().samples[(size_t) q];
    const double T = ceThr / 100.0, R = ceRatio / 100.0, G = ceLevel / 100.0;
    const double ka = ceAtk == 0 ? 1.0 : 1.0 - std::exp (-1.0 / (1.0 + ceAtk * 4.0)), kr = ceRel == 0 ? 1.0 : 1.0 - std::exp (-1.0 / (1.0 + ceRel * 40.0));
    std::vector<double> y (sm.pcm.size()); double env = 0, peak = 0;
    for (size_t i = 0; i < y.size(); ++i)
    {
        const double x = sm.pcm[i] / 32768.0, ax = std::fabs (x);
        env += (ax > env ? ka : kr) * (ax - env);
        const double e = std::max (env, 1e-6), eo = e <= T ? e : T + (e - T) * R;
        y[i] = x * (eo / e) * G; peak = std::max (peak, std::fabs (y[i]));
    }
    const double k = ceNorm && peak > 1e-9 ? 1.0 / peak : 1.0;
    if (! ceNorm && peak > 1.0) { dlgHead = "Attention !"; dlgHeadCol = 15; tsMsg = " LEVEL OVERFLOW"; svSt = SvSt::CantExec; return false; }
    for (size_t i = 0; i < y.size(); ++i) sm.pcm[i] = (int16_t) std::max (-32768.0, std::min (32767.0, std::round (y[i] * k * 32767.0)));
    return true;
}

// ---- Insert / Mixing / Combine ----
int Ui::inSlot1() const { const int d = loopSampleBase(); return inS1 >= 0 && inS1 < (int) mem().samples.size() ? inS1 : d; }
int Ui::inSlot2() const { const int d = loopSampleBase(); return inS2 >= 0 && inS2 < (int) mem().samples.size() ? inS2 : d; }      // capture 13.12. 11:40: Source2 starts with the Destin sample

// field ids: 1 From1, 2 To1, 3 Level1, 4 Fade1(From), 5 Fade2(To), 6 From2, 7 To2, 8 Level2, 9 Fade3, 10 Fade4, 11 delay (Mixing)
int Ui::inFieldAt (int x, int y, int& row, int& endCol) const
{
    if ((pageId != "Insert" && pageId != "Mixing" && pageId != "Combine") || overlay != Overlay::None || loopSample() < 0 || opSt != 0 || selSample || ascii) return 0;
    row = y / kCellH; const int c = x / kCellW; const bool val = c >= 2 && c <= 16, fad = c >= 24 && c <= 38; if (! val && ! fad) return 0;      // user 14.12. 10:09: label + value (as Truncate: label bar = Dec/Inc)
    endCol = val ? 16 : 38;
    if (pageId == "Combine")
    {
        if (row == 7) return val ? 2 : 5;
        if (row == 8 && val) return 3; if (row == 11 && val) return 6; if (row == 12 && val) return 8;
        return 0;
    }
    if (row == 7) return val ? 1 : 4; if (row == 8) return val ? 2 : 5; if (row == 9 && val) return 3;
    if (row == 11) return val ? 6 : (pageId == "Mixing" ? 9 : 0); if (row == 12) return val ? 7 : (pageId == "Mixing" ? 10 : 0); if (row == 13) return val ? 8 : (pageId == "Mixing" && c >= 24 ? 11 : 0);
    return 0;
}

long Ui::inGet (int id) const
{
    const auto& m1 = mem().samples[(size_t) inSlot1()]; const auto& m2 = mem().samples[(size_t) inSlot2()];
    switch (id) { case 1: return inF1; case 2: return inT1 >= 0 ? inT1 : m1.susE; case 3: return inLv1; case 4: return inFd1; case 5: return inFd2; case 6: return inF2; case 7: return inT2 >= 0 ? inT2 : m2.susE;
                  case 8: return inLv2; case 9: return inFd3; case 10: return inFd4; default: return inDelay; }
}

void Ui::inSet (int id, long v)
{
    switch (id) { case 1: inF1 = v; break; case 2: inT1 = v; break; case 3: inLv1 = (int) v; break; case 4: inFd1 = v; break; case 5: inFd2 = v; break; case 6: inF2 = v; break; case 7: inT2 = v; break;
                  case 8: inLv2 = (int) v; break; case 9: inFd3 = v; break; case 10: inFd4 = v; break; default: inDelay = v; break; }
}

void Ui::inStep (int id, int dir, long step)
{
    const auto& m1 = mem().samples[(size_t) inSlot1()]; const auto& m2 = mem().samples[(size_t) inSlot2()];
    long v = inGet (id) + dir * step;
    switch (id)
    {
        case 1: v = std::max (0L, std::min (v, inGet (2))); break;
        case 2: v = std::max (inF1, std::min (v, m1.words)); break;
        case 6: v = std::max (0L, std::min (v, inGet (7))); break;
        case 7: v = std::max (inF2, std::min (v, m2.words)); break;
        case 3: case 8: v = std::max (0L, std::min (127L, v)); break;
        case 11: v = std::max (0L, std::min (99999L, v)); break;
        default: v = std::max (0L, std::min (99999L, v)); break;
    }
    inSet (id, v);
}

static std::string po (std::string v) { while (v.size() < 8) v.insert (0, " "); return v; }       // blank cells in front: a pair above the number shows blank (captures 14.12. 09:45: the higher digit places are lit white without a digit)
bool Ui::inGroup (int x, int y, int& id, int& row, int& col0, int& n, long& step) const
{
    int endCol = 0; id = tsSearch ? 0 : inFieldAt (x, y, row, endCol); if (id == 0) return false;      // (not in the W.Graph view)
    const int c = x / kCellW; step = 1;
    if (endCol == 16 && c < 11) { col0 = 2; n = 9; return true; }                                      // label bar (cols 2-10): Dec / Inc by 1 (as Truncate, captures 14.12. 08:16; Rule 4)
    if (endCol == 38 && c < 34) { col0 = 24; n = 10; return true; }                                    // right label (-Fade / delay, cols 24-33)
    const int maxD = id == 3 || id == 8 ? 3 : endCol == 38 ? 5 : 6;                                    // user 14.12. 09:49: every digit pair of the field, also above the number
    const int i = std::max (0, std::min (maxD - 1, endCol - c)), g = i / 2;
    n = 2; col0 = endCol - (g * 2 + 1);
    for (int k = 0; k < g; ++k) step *= 100;
    return true;
}

// Exec: Insert = Source2 From..To is put into Source1 at its From, Source1 is kept up to To (GUESSED; the manual p.3-60 is not in the OCR);
// Mixing = both areas are added (Source2 shifted by delay words); Combine = Source1 up to To, then Source2 from From to the end, cross fade over -Fade.
// Levels 0..127 = gain, fades linear; the result replaces Destin (loop reset to the whole sample like Cut & Splice).
bool Ui::inRun()
{
    const int dest = loopSample(); if (dest < 0) return false;
    const int a = inSlot1(), b = inSlot2();
    const auto& m1 = mem().samples[(size_t) a]; const auto& m2 = mem().samples[(size_t) b]; auto& md = mem().samples[(size_t) dest];
    static const double kHz[8] = { 48, 44.1, 24, 22.05, 30, 15, 32, 16 };
    const double rd = kHz[md.fcode & 7];
    auto src = [&] (const DiskVolume::Smp& m, long from, long to, int lv)                                              // area as doubles at the Destin rate
    {
        std::vector<double> o; const long n = (long) m.pcm.size(); to = std::min (to, n); if (to <= from) return o;
        const double rat = rd / kHz[m.fcode & 7], g = lv / 127.0; const long cnt = std::max (1L, (long) std::llround ((double) (to - from) * rat));
        for (long i = 0; i < cnt; ++i) { const double p = (double) from + (double) i / rat; const long k = (long) p; const double f = p - (double) k; const double v0 = m.pcm[(size_t) k], v1 = k + 1 < n ? m.pcm[(size_t) (k + 1)] : v0; o.push_back ((v0 + (v1 - v0) * f) * g); }
        return o;
    };
    auto fadeIn = [] (std::vector<double>& v, long f) { for (long i = 0; i < std::min<long> (f, (long) v.size()); ++i) v[(size_t) i] *= (double) i / (double) f; };
    auto fadeOut = [] (std::vector<double>& v, long f) { for (long i = 0; i < std::min<long> (f, (long) v.size()); ++i) v[v.size() - 1 - (size_t) i] *= (double) i / (double) f; };
    const long f1 = inGet (1), t1 = inGet (2), f2 = inGet (6), t2 = inGet (7);
    std::vector<double> out;
    if (pageId == "Insert")
    {
        auto p2 = src (m2, f2, t2, inLv2); if (p2.empty()) return opCant ("   From-To = 0");
        auto head = src (m1, 0, f1, inLv1), tail = src (m1, f1, t1, inLv1);
        fadeOut (head, inFd1); fadeIn (tail, inFd2);
        out = head; out.insert (out.end(), p2.begin(), p2.end()); out.insert (out.end(), tail.begin(), tail.end());
    }
    else if (pageId == "Mixing")
    {
        auto p1 = src (m1, f1, t1, inLv1), p2 = src (m2, f2, t2, inLv2); if (p1.empty() && p2.empty()) return opCant ("   From-To = 0");
        fadeIn (p1, inFd1); fadeOut (p1, inFd2); fadeIn (p2, inFd3); fadeOut (p2, inFd4);
        out.assign (std::max ((size_t) p1.size(), (size_t) inDelay + p2.size()), 0.0);
        for (size_t i = 0; i < p1.size(); ++i) out[i] += p1[i];
        for (size_t i = 0; i < p2.size(); ++i) out[(size_t) inDelay + i] += p2[i];
    }
    else
    {
        auto p1 = src (m1, 0, t1, inLv1), p2 = src (m2, f2, (long) m2.pcm.size(), inLv2); if (p2.empty()) return opCant ("   From-To = 0");
        const size_t ov = std::min<size_t> ((size_t) inFd2, std::min (p1.size(), p2.size()));
        out = p1; out.resize (p1.size() + p2.size() - ov, 0.0);
        for (size_t i = 0; i < p2.size(); ++i)
        {
            const size_t k = p1.size() - ov + i;
            if (i < ov) { const double w = (double) (i + 1) / (double) (ov + 1); out[k] = p1[k] * (1.0 - w) + p2[i] * w; } else out[k] = p2[i];
        }
    }
    const int oldBlocks = md.blocks; const long n = (long) out.size();
    md.pcm.assign ((size_t) n, 0); for (long i = 0; i < n; ++i) md.pcm[(size_t) i] = (int16_t) std::max (-32768.0, std::min (32767.0, std::round (out[(size_t) i])));
    md.words = n; md.blocks = std::max (1, (int) ((n + 4607) / 4608));
    md.susS = 0; md.susE = std::max (0L, n - 15); md.relS = std::max (0L, n - 5); if (md.relE >= 0) md.relE = std::max (0L, n - 1);
    tsFreed += 0.1 * (oldBlocks - md.blocks);
    inF1 = 0; inT1 = -1; inF2 = 0; inT2 = -1; inFd1 = inFd2 = inFd3 = inFd4 = 0; inDelay = 0;
    return true;
}

// message line "Now Working" / "Complete" (photo 98cd7098 / b719c6ae look)
void Ui::drawOpMsg (Screen& s) const
{
    if (opSt == 0) return;
    s.cellFill (2, 0, 40, 1, Blue);
    if (opSt == 2) s.textPx (26, 16, "!!", Yellow, 8); else for (int xo : { 2, 10 }) { s.fill (2 * kCellW + xo, 2 * kCellH, 2, 5, Yellow); s.fill (2 * kCellW + xo, 2 * kCellH + 6, 2, 1, Yellow); }
    s.text (2, 3, opSt == 2 ? "Complete" : "Now Working", Yellow);
}

void Ui::drawInHover (Screen& s) const
{
    int id = 0, row = 0, c0 = 0, n = 0; long st = 1;
    if (! inGroup (mx, my, id, row, c0, n, st)) return;
    if (n > 2) { s.lit (row, c0, n); return; }                                                        // label bar: white, label blue
    const std::string v = po (std::to_string (inGet (id))); int ec = 0, r2 = 0; inFieldAt (mx, my, r2, ec);
    s.field (row, c0, n, v.substr (v.size() - (size_t) (ec - c0 + 1), (size_t) n), Blue, (int) White, Align::Right);
}

// Auto Trun/Norm list: the digit group of a row number under the pointer (like the sample number of the Sampling page; photo 03799cfe: both digits of "36" inverse)
bool Ui::atnNumGroup (int x, int y, int& col0, int& n, long& step) const
{
    if (overlay != Overlay::None || y < 7 * kCellH || y >= 23 * kCellH || x < 5 * kCellW || x >= 8 * kCellW) return false;
    const int i = std::max (0, std::min (2, 7 - x / kCellW)), g = i / 2;                                 // user 14.12. 09:49: also the hundreds place when the number is shorter
    n = std::min (2, 3 - g * 2); col0 = 7 - (g * 2 + n - 1);
    step = 1; for (int k = 0; k < g; ++k) step *= 100;
    return true;
}

void Ui::smpNumHover (Screen& s, const std::string& num) const
{
    int c0 = 0, n = 0; long st = 1;
    if (overlay == Overlay::None && smpNumGroup (mx, my, c0, n, st)) s.field (4, c0, n, po (num).substr (po (num).size() - (size_t) (5 - c0), (size_t) n), Blue, White, Align::Right);
}

void Ui::stepOrigKey (int dir)
{
    const int q = loopSample(); if (q < 0) return;
    auto& sm = mem().samples[(size_t) q];
    const int k = std::max (21, std::min (108, sm.key + (dir < 0 ? -1 : 1)));
    if (k == sm.key) return;
    sm.key = k;
    if (onSound) onSound (std::make_shared<const DiskVolume> (mem()));
}

void Ui::stepSmpTarget (int dir, long step)
{
    dir = (int) ((long) dir * step);
    const int freeSlot = freeSlotIdx();                                            // the next free sample number
    int cur = smpTarget < 0 ? freeSlot : smpTarget;
    cur = std::max (0, std::min (511, cur + dir));                                 // all 512 positions can be reached, empty ones too (screenshot)
    smpTarget = cur == freeSlot ? -1 : cur;
}

bool Ui::wheel (int x, int y, int n)
{
    if (pageId == "DiskSave" && overlay == Overlay::None && hdSaveMode() && svSt == SvSt::Idle && y >= 8 * kCellH && y < 24 * kCellH)
    { const int cnt = (int) svHdList().size(); svTop = std::max (0, std::min (std::max (0, cnt - 16), svTop + (n > 0 ? 1 : -1))); return true; }
    if (cdDiscAt (x, y) >= 0) { const int d = (cdDiscAt (x, y) + (n > 0 ? 1 : 5)) % 6; if (onCdDisc) onCdDisc (d); if (diskCd == onCd().id) { diskMarks = 0; diskTop = 0; } return true; }   // "[n]": wheel changes the disk
    mx = x; my = y;
    if (pageId == "LoopSmooth" && n != 0) { const int f = qlField (x, y); if ((f >= 0 && f < 40) || (f >= 51 && f < 55) || (f >= 60 && f < 70)) { int c0 = 0, nn = 0; long st = 1; qlGroup (f, x, c0, nn, st); for (int k = 0; k < std::abs (n) && k < 64; ++k) qlEdit (f, n > 0 ? 1 : -1, st); return true; } { int sd = 0; if (scrollAt (x, y, sd)) { scrollDown (sd, n > 0 ? 1 : -1); return true; } }      // user 14.12. 09:06: held move box keeps scrolling (marked area too)
        if (! onSampName (x, y) && ! onOrigKey (x, y)) return false; }
    { int r = 0, c0 = 0, nn = 0; long st = 1; if (n != 0 && tsGroup (x, y, r, c0, nn, st)) { tsStep (r, n > 0 ? 1 : -1, st); return true; } }
    { int r = 0, c0 = 0, nn = 0; long st = 1; if (n != 0 && trGroup (x, y, r, c0, nn, st)) { trStep (r, n > 0 ? 1 : -1, st); return true; } }
    if (n != 0 && pageId == "DiskLoad" && overlay == Overlay::None && ldSt == LdSt::Idle && diskCd >= 0 && y >= 8 * kCellH && y < 24 * kCellH && x < 30 * kCellW)   // file list longer than 16 rows: the wheel scrolls (GUESS)
    {
        const int nf = (int) driveList()[(size_t) diskCd].files.size();
        diskTop = std::max (0, std::min (std::max (0, nf - 16), diskTop - (n > 0 ? 1 : -1)));
        return true;
    }
    if (n != 0 && pageId == "DiskConvert" && overlay == Overlay::None && akaiOn())
    {
        const int f = akaiFieldAt (x, y);
        if (f == 1 || f == 2) { akaiStep (f, n > 0 ? 1 : -1); return true; }
        if (y >= 8 * kCellH && y < 23 * kCellH) { const int np = (int) akaiProgs().size(); akTop = std::max (0, std::min (std::max (0, np - 15), akTop - (n > 0 ? 1 : -1))); return true; }
    }
    { int id = 0, r = 0, c0 = 0, nn = 0; long st = 1; if (n != 0 && inGroup (x, y, id, r, c0, nn, st)) { inStep (id, n > 0 ? 1 : -1, st); return true; } }
    if (n != 0 && bcField (x, y)) { bcStep (bcField (x, y), n > 0 ? 1 : -1); return true; }
    if (n != 0 && rcField (x, y)) { rcStep (rcField (x, y), n > 0 ? 1 : -1); return true; }
    if (n != 0 && ceField (x, y)) { ceStep (ceField (x, y), n > 0 ? 1 : -1); return true; }
    if (n != 0 && dfField (x, y)) { dfStep (dfField (x, y), n > 0 ? 1 : -1); return true; }
    if (n != 0 && tsYAt (x, y)) { tsYStep (n > 0 ? 1 : -1); return true; }
    if (n != 0 && tsXAt (x, y)) { tsXStep (n > 0 ? 1 : -1); return true; }
    if (n != 0 && wgFieldAt (x, y)) { wgStep (wgFieldAt (x, y), n > 0 ? 1 : -1, std::abs (n)); return true; }
    { int sd = 0; if (n != 0 && scrollAt (x, y, sd)) { scrollDown (sd, n > 0 ? 1 : -1); return true; } }       // move boxes: the held button keeps moving (user 14.12.: also on the other pages)
    if (n != 0 && tsField (x, y)) { tsFieldStep (tsField (x, y), n > 0 ? 1 : -1); return true; }
    if (pageId == "AutoTrunNorm" && n != 0 && (atnOnMode (x, y) || atnOnFade (x, y))) { atnStep (n, atnOnFade (x, y)); return true; }
    if (pageId == "AutoTrunNorm" && n != 0) { int c0 = 0, nn = 0; long st = 1; if (atnNumGroup (x, y, c0, nn, st)) { atnTop = std::max (0, std::min (512 - 16, atnTop + (n > 0 ? 1 : -1) * (int) st)); return true; } }
    if (selPatch && ! ascii) { patTop = std::max (0, std::min ((patPart == -2 ? kPerfSlots : patPart == -4 ? kPtSlots : kPatSlots) - 13, patTop - (n > 0 ? 1 : -1))); return true; }
    if (selSample && ! ascii) { selTop = std::max (0, std::min (512 - 13, selTop - (n > 0 ? 1 : -1))); return true; }
    if (onOrigKey (x, y) && n != 0) { stepOrigKey (n > 0 ? 1 : -1); return true; }
    if (onSampName (x, y) && n != 0) { { int c0 = 0, nn = 0; long st = 1; smpNumGroup (x, y, c0, nn, st); stepSmpTarget (n > 0 ? 1 : -1, st); } return true; }
    if (onPerfNumber (x, y) && n != 0) { selectPerf (curPerf + (n > 0 ? 1 : -1) * std::min (16, std::abs (n))); return true; }
    if (onPartialName (x, y) && n != 0) { stepPartial (n > 0 ? 1 : -1); return true; }
    if (n != 0 && envFieldAt (x, y) >= 0) { for (int k = 0; k < std::abs (n) && k < 16; ++k) editEnv (envFieldAt (x, y), n > 0 ? 1 : -1); return true; }
    if (n != 0 && onPartNum (x, y)) { partTop = std::max (0, std::min (16 - (kbdOn ? 8 : 16), topPart() + (n > 0 ? 1 : -1) * std::min (8, std::abs (n)))); return true; }       // GUESS 11.12.: Dec/Inc on the part number scrolls the shown parts (8 rows with the keyboard); the real unit has 32 parts
    if (n != 0 && onDisplayPart (x, y)) { for (int k = 0; k < std::abs (n) && k < 16; ++k) stepDisplayPart (n > 0 ? 1 : -1); return true; }
    if (pageId != "PerfPlay1" || overlay != Overlay::None || ! partsOn() || n == 0) return false;
    if (y < 7 * kCellH || y >= (7 + (kbdOn ? 8 : 16)) * kCellH) return false;
    const int p = y / kCellH - 7 + topPart(), f = partField (x);
    if (f < 0) return false;
    for (int k = 0; k < std::abs (n) && k < 16; ++k) editPart (p, f, n > 0 ? 1 : -1);          // the held button repeats in bigger steps
    return true;
}

bool Ui::onDisplayPart (int x, int y) const       // Play page "Display Part n" (photo 09.12.: cols 1-14 of row 16, white bar + blue text on mouse over, Dec/Inc): the only place that chooses the displayed part
{
    return pageId == "PerfPlay1" && overlay == Overlay::None && kbdOn && ! splitDemo && playCount() > 0 && ! selSample && ! ascii && y >= 16 * kCellH && y < 17 * kCellH && x >= kCellW && x < 15 * kCellW;
}
void Ui::stepDisplayPart (int dir) { selPart = std::max (0, std::min (15, (selPart >= 0 ? selPart : 0) + dir)); }

int Ui::holdDir (int x, int y, int dir) const      // button held on a value field of the selected part: repeats like on the S-550 (left lowers, right raises)
{
    if (pageId == "PerfEQ" && overlay == Overlay::None) return eqFieldAt (x, y) >= 0 ? dir : 0;
    if (pageId == "MidiFilter" && overlay == Overlay::None) return mfFieldAt (x, y) >= 0 ? dir : 0;
    if (pageId == "ChannelConv" && overlay == Overlay::None) { const int f = cuFieldAt (x, y); return f >= 0 && f < 35 ? dir : 0; }
    if (pageId == "CopyMidiEQ" && overlay == Overlay::None) return cmFieldAt (x, y) == 2 ? dir : 0;
    if (pageId == "MidiMonitor" && overlay == Overlay::None) { const int f = mmFieldAt (x, y); return f >= 0 && f < 3 ? dir : 0; }
    if (pageId == "QuickLoad" && overlay == Overlay::None) return qlTargetAt (x, y) ? dir : 0;
    { int r = 0, c0 = 0, nn = 0; long st = 1; if (tsGroup (x, y, r, c0, nn, st)) return dir; }
    { int r = 0, c0 = 0, nn = 0; long st = 1; if (trGroup (x, y, r, c0, nn, st)) return dir; }
    if (pageId == "DiskConvert" && overlay == Overlay::None && akaiOn()) { const int f = akaiFieldAt (x, y); if (f == 1 || f == 2) return dir; }
    { int id = 0, r = 0, c0 = 0, nn = 0; long st = 1; if (inGroup (x, y, id, r, c0, nn, st)) return dir; }
    if (bcField (x, y)) return dir;
    if (rcField (x, y)) return dir;
    if (ceField (x, y) && ceField (x, y) != 6) return dir;
    if (dfField (x, y) && dfField (x, y) != 1) return dir;
    if (tsYAt (x, y) || tsXAt (x, y) || wgFieldAt (x, y)) return dir;
    if (tsField (x, y) && tsField (x, y) != 3) return dir;
    if (pageId == "AutoTrunNorm" && atnOnMode (x, y)) return dir;
    if (pageId == "AutoTrunNorm") { int c0 = 0, nn = 0; long st = 1; return atnNumGroup (x, y, c0, nn, st) ? dir : 0; }       // row number: held button scrolls the list (left Dec, right Inc)
    if (overlay == Overlay::PartMap) { const int i = itemAt (x, y); return i >= 0 && i < 16 && playCount() > 0 ? dir : 0; }       // Part Map: program number of a part repeats
    if (onOrigKey (x, y)) return dir;
    { int sd = 0; if (scrollAt (x, y, sd)) return dir; }                                          // scroll switch beside graphic C: held button repeats
    if (pageId == "LoopSmooth" && onSampName (x, y)) return dir;                                  // held button on the sample line repeats (Dec / Inc of the sample number)
    if (pageId == "LoopSmooth") { const int f = qlField (x, y); return (f >= 0 && f < 30 && f != 20 && f != 23) || (f >= 51 && f < 55) || (f >= 60 && f < 70) ? dir : 0; }
    if (envFieldAt (x, y) >= 0 || onPartialName (x, y) || onPerfNumber (x, y) || onSampName (x, y)) return dir;
    if (onDisplayPart (x, y)) return dir;
    if (pageId != "PerfPlay1" || overlay != Overlay::None || ! partsOn() || selSample || ascii) return 0;
    if (y < 7 * kCellH || y >= (7 + (kbdOn ? 8 : 16)) * kCellH) return 0;
    return partField (x) >= 0 || onPartNum (x, y) ? dir : 0;
}

std::string Ui::timeStr (double sec)
{
    const int t = (int) std::ceil (sec * 10.0 - 1e-9);                       // the real unit rounds the times up
    return std::to_string (t / 10) + "," + std::to_string (t % 10);
}
int Ui::pcOf (int patch) const
{
    const auto& pc = mem().patchPc;
    return patch >= 0 && patch < (int) pc.size() ? pc[(size_t) patch] : patch;
}
void Ui::emitMidi (const uint8_t* m, int n)
{
    if (! onMidi) return;
    const bool was = inSend; inSend = true;                       // the host feeds every message back (midiFeed -> midiIn): our own messages must not change the parts again
    onMidi (m, n);
    inSend = was;
}

bool Ui::midiIn (const uint8_t* m, int n)
{
    if (pageId == "MidiMonitor") mmFeed (m, n);
    if (dlRun && n >= 3 && (m[0] & 0xf0) == 0x90 && m[2] > 0) dlLogNote (m[0] & 15, m[1]);     // Listen Delete: every Note On is logged
    if (n >= 3 && (m[0] & 0xf0) == 0x90 && m[2] > 0) lastVel = m[2];                       // Partial SMT graph: arrow at the velocity of the last note
    if (inSend) return false;
    if (pageId == "PatchSplit" && n >= 3 && (m[0] & 0xf0) == 0x90 && m[2] > 0 && m[1] >= 21 && m[1] <= 108 && patchHave() && overlay == Overlay::None)
    {
        if (splMidi == 0) { curNote = m[1]; return true; }                                  // MIDISel: the note becomes the Note#
        if (splMidi == 1)                                                                    // MIDISet: the selected partial is split to this key and the note sounds with it
        {
            splitSync(); splitSet (m[1], m[1]);
            if (onNote) { const bool was = inSend; inSend = true; onNote (kbCh(), m[1], true); inSend = was; splHeld[m[1]] = true; }
            return true;
        }
    }
    if (pageId == "PatchSplit" && n >= 3 && ((m[0] & 0xf0) == 0x80 || ((m[0] & 0xf0) == 0x90 && m[2] == 0)) && m[1] < 128 && splHeld[m[1]])
    {
        splHeld[m[1]] = false;
        if (onNote) { const bool was = inSend; inSend = true; onNote (kbCh(), m[1], false); inSend = was; }
        return true;
    }
    if (n < 2 || playCount() == 0 || m[0] < 0x80 || m[0] >= 0xf0) return false;
    const int ch = (m[0] & 15) + 1, type = m[0] & 0xf0;
    bool changed = false;
    for (int p = 0; p < 16; ++p)
    {
        auto& q = part[p];
        if (q.ch != ch || cuOff[p]) continue;
        if (type == 0xc0 && ! mfv[0][ch - 1]) continue;                                 // MIDI Filter: Prog / Vol / Pan blocked on this channel
        if (type == 0xb0 && n >= 3 && ((m[1] == 7 && ! mfv[5][ch - 1]) || (m[1] == 10 && ! mfv[6][ch - 1]))) continue;
        if (type == 0xc0)                                                               // Program Change: the patch with that number
        {
            const auto& pc = mem().patchPc;
            for (size_t i = 0; i < pc.size(); ++i) if (pc[i] == m[1] && q.patch != (int) i) { q.patch = (int) i; changed = true; break; }
        }
        else if (type == 0xb0 && n >= 3 && m[1] == 7 && q.lev != m[2]) { q.lev = m[2]; changed = true; }
        else if (type == 0xb0 && n >= 3 && m[1] == 10) { const int v = std::max (-32, std::min (32, (m[2] - 64 + (m[2] >= 64 ? 1 : 0)) / 2)); if (v != q.pan) { q.pan = v; changed = true; } }
    }
    if (changed) publishParts();
    return changed;
}

// Select Target / Select Volume ID of Disk Load (photos of a real S-760)
static const char* const kTgName[8] = { "Volume", "Perform", "Patch", "Partial", "Sample", "Partial PRM", "Patch PRM", "Perform PRM" };
static const char* const kTgCode[8] = { "Volm", "Pfom", "Pach", "Prtl", "Samp", "PrPM", "PaPM", "PfPM" };
static const int kIdBtn[3][2] = { { 169, 76 }, { 281, 64 }, { 377, 76 } };       // Sort / All / Make: x, width (y 165, height 15)
static std::vector<std::string>& volIds()
{
    static std::vector<std::string> v = { "ATK", "BRS", "BS", "BTS", "CHD", "CLP", "CMB", "CYM", "DJ", "DRM", "ENV", "ETH", "FLT", "FRT", "FX", "GTR", "HAT", "HIT", "HRP", "HUM",
        "KEY", "KIK", "KIT", "MLT", "NOI", "ORG", "PAD", "PLK", "PNO", "PRC", "REV", "SAX", "SBS", "SCI", "SEQ", "SFX", "SNG", "SNP", "SNR", "STR", "SWP", "SYN", "TEK", "TLK", "TOM",
        "VOX", "WND", "60", "65", "70", "72", "75", "77", "80", "81", "82", "83", "84", "85", "86", "87", "88", "89", "90", "91" };
    return v;
}

static int menuRows (int n) { return n == 10 ? 2 * n + 1 : rowStep (n) == 2 ? 2 + 2 * n : n + 3; }

static const int kRnBx[3] = { 218, -1, 330 }, kRnBw[3] = { 92, 0, 76 }, kRnBy = 133;                  // Rename Partials confirmation: Yes x 218-309, No x 330-405, y 133-146 (photos 15.12. 16:14)
static int rnBtnAt (int x, int y) { if (y < kRnBy || y >= kRnBy + 14) return -1; for (int b = 0; b < 3; b += 2) if (x >= kRnBx[b] && x < kRnBx[b] + kRnBw[b]) return b; return -1; }
static const int kSqBx[3] = { 202, -1, 314 }, kSqBw[3] = { 92, 0, 76 }, kSqBy = 125;                  // Set Mono/Stereo confirmation (photos 15.12. 16:49)
static int sqBtnAt (int x, int y) { if (y < kSqBy || y >= kSqBy + 14) return -1; for (int b = 0; b < 3; b += 2) if (x >= kSqBx[b] && x < kSqBx[b] + kSqBw[b]) return b; return -1; }
static const int kStBx[3] = { 202, -1, 330 }, kStBw = 108, kStBy = 117;                               // Set Stereo: Mono x 202-309, Stereo x 330-437, y 117-130 (photo 15:04)
static int stBtnAt (int x, int y) { if (y < kStBy || y >= kStBy + 14) return -1; for (int b = 0; b < 3; b += 2) if (x >= kStBx[b] && x < kStBx[b] + kStBw) return b; return -1; }

bool Ui::menuRect (int& x, int& y, int& w, int& h) const
{
    if (overlay == Overlay::Jump) { x = 136; y = 36; w = 400; h = 112; return true; }                 // photos 15.12. 13:09: x 137-535, y 37-148
    if (overlay == Overlay::Mark) { x = 56; y = 36; w = 400; h = 112; return true; }                  // photo 13:07: the same window 80 px further left
    if (overlay == Overlay::FileInfo) { x = 120; y = 28; w = 400; h = 136; return true; }
    if (overlay == Overlay::VolInfo) { x = 40; y = 68; w = 560; h = 68; return true; }
    if (overlay == Overlay::SoloMute) { x = 56; y = 60; w = 528; h = 128; return true; }
    if (overlay == Overlay::PartMap) { x = 56; y = 60; w = 528; h = 120; return true; }
    if (overlay == Overlay::SelectDrive) { x = 232; y = 52; w = 352; h = 128; return true; }
    if (overlay == Overlay::SelectTarget) { x = 40; y = 52; w = 336; h = pageId == "DiskSave" ? 72 : 96; return true; }       // measured on photos (Disk Save: five targets, photo 18.12. 15:01)
    if (overlay == Overlay::SelectVolId) { x = 104; y = 36; w = 416; h = 152; return true; }
    if (overlay == Overlay::Cmd && cmdKind == 2) { x = 8; y = 60; w = 624; h = 120; return true; }  // Partial Template (photo 15.12. 15:03)
    if (overlay == Overlay::Cmd && cmdKind == 3) { x = 8; y = 60; w = 624; h = 78; return true; }   // Sample Set stereo/mono (photo 15.12. 15:04)
    if (overlay == Overlay::Cmd) { x = 120; y = 44; w = 400; h = 112; return true; }              // Rename Partials confirmation (photos 15.12. 16:14): x 120-519, y 44-155
    if (overlay == Overlay::Init) { x = 56; y = 36; w = 528; h = 160; return true; }               // Initialize list (captures 12.12. 14:12 / 14:13: frame as Select Sample, 48 px further left)
    if (overlay != Overlay::TabMenu) return false;
    const auto& m = menuOf (menuTab);
    x = m.col * kCellW - 8; w = m.cols * kCellW + 16;
    y = menuTab == 6 ? 36 : 20; h = menuRows ((int) m.items.size()) * kCellH + 8;                 // the Command menu hangs below the title row
    return true;
}

int Ui::itemAt (int x, int y) const
{
    if (overlay == Overlay::Cmd)                                    // command dialogs: Template rows 0-9 / [Set] 20-29, Set Stereo Source1 0 / Source2 1, buttons 100-102
    {
        if (cmdKind == 3 && cmdAsk) { const int b = sqBtnAt (x, y); return b >= 0 ? 100 + b : -1; }
        if (cmdKind == 3) { const int b = stBtnAt (x, y); if (b >= 0) return 100 + b; }
        else if (cmdKind == 1) { const int b = rnBtnAt (x, y); return b >= 0 ? 100 + b : -1; }
        else if (cmdKind != 2 && y >= 173 && y < 187) { static const int bx[3] = { 122, 250, 394 }, bw[3] = { 108, 124, 124 }; for (int b = 0; b < 3; ++b) if (x >= bx[b] && x < bx[b] + bw[b]) return 100 + b; return -1; }
        const int r = y / kCellH;
        if (cmdKind == 2 && r >= 11 && r <= 20) { if (x >= 35 * kCellW && x < 38 * kCellW) return 20 + r - 11; if (x >= 19 * kCellW && x < 35 * kCellW) return 10 + r - 11; if (x >= 2 * kCellW && x < 18 * kCellW) return r - 11; }
        if (cmdKind == 3 && ! cmdAsk && (r == 10 || r == 12) && x >= 10 * kCellW && x < 31 * kCellW) return r == 10 ? 0 : 1;
        if (cmdKind == 3 && ! cmdAsk && (r == 10 || r == 12) && x >= kCellW && x < 2 * kCellW) return r == 10 ? 40 : 41;      // file symbol
        return -1;
    }
    int rx, ry, rw, rh;
    if (! menuRect (rx, ry, rw, rh) || x < rx || x >= rx + rw || y < ry || y >= ry + rh) return -1;
    if (overlay == Overlay::FileInfo) return onInfoArrows (x, y) ? 0 : -1;
    if (overlay == Overlay::VolInfo) return -1;
    if (overlay == Overlay::PartMap)                                // value field of a part (4 cells): Dec / Inc
    {
        const int p = pmPartAt (x, y); if (p < 0) return -1;
        const int c0 = 4 + 8 * (p / 8);
        return x >= (c0 + 3) * kCellW ? p : -1;
    }
    if (overlay == Overlay::SoloMute)
    {
        for (int b = 0; b < 4; ++b) if (x >= 122 + 128 * b && x < 182 + 128 * b && y >= 165 && y < 179) return 64 + b;       // All buttons
        const int p = smPartAt (x, y); if (p < 0) return -1;
        const int c0 = 4 + 8 * (p / 8);
        return 2 * p + (x >= (c0 + 5) * kCellW ? 1 : 0);
    }
    if (overlay == Overlay::SelectDrive)
    {
        if (x >= 346 && x < 421 && y >= 157 && y < 172) return 10;                  // Scan button
        if (brkAt (x, y) >= 0) return -1;                                             // "[n]" / "[-]" is its own field
        const int r = y / kCellH - 9;
        return x >= 15 * kCellW && x < 32 * kCellW && r >= 0 && r < (int) availDrives().size() ? r : -1;       // only where the row bar is drawn (bullet col 15, name cols 16-31; photo 15.12. 10:05): "[-]" and the empty margin select nothing (user 15.12. 11:51)
    }
    if (overlay == Overlay::SelectTarget) { const int r = y / kCellH - 9; return x >= 56 && x < 360 && r >= 0 && r < (pageId == "DiskSave" ? 5 : 8) ? r : -1; }
    if (overlay == Overlay::SelectVolId)
    {
        if (y >= 165 && y < 180) { for (int b = 0; b < 3; ++b) if (x >= kIdBtn[b][0] && x < kIdBtn[b][0] + kIdBtn[b][1]) return 100 + b; return -1; }
        if (x >= 441 && x < 501 && y >= 53 && y < 67) return 110;
        const int r = y / kCellH - 7, c = (x / kCellW - 8) / 4;
        const int k = r * 5 + c;
        return r >= 0 && r < 13 && x >= 128 && x < 128 + 5 * 64 && (x / kCellW - 8) % 4 < 3 && k < (int) volIds().size() ? k : -1;
    }
    if (overlay == Overlay::Jump || overlay == Overlay::Mark)                // the row bar (photos 13:07 / 13:09): name cols 13-31 (Mark 8-26); numbers do not react
    {
        if (overlay == Overlay::Mark && markAsk >= 0) return -1;
        const int r = y / kCellH - 7, c0 = overlay == Overlay::Jump ? 13 : 8;
        return r >= 0 && r < (int) jumpList.size() && x >= c0 * kCellW && x < (c0 + 19) * kCellW ? r : -1;
    }
    if (overlay == Overlay::Init)                                   // rows of the list 0..12, TG 110, buttons 100 AllOn/Off, 101 Initial, 102 VolInfo
    {
        if (y >= 6 * kCellH && y < 7 * kCellH && x >= 4 * kCellW && x < 13 * kCellW) return 110;
        if (y >= 8 * kCellH && y < 21 * kCellH && x >= 4 * kCellW && x < 36 * kCellW) { const int i = initTop + y / kCellH - 8; return i < initCount() ? y / kCellH - 8 : -1; }
        if (y >= 173 && y < 187) { if (x >= 122 && x < 230) return 100; if (x >= 250 && x < 374) return 101; if (x >= 394 && x < 518) return 102; }
        return -1;
    }
    if (x < rx + 8 || x >= rx + rw - 8) return -1;                  // frame
    const int n = (int) menuOf (menuTab).items.size();
    const int r = y / kCellH - (ry + 4) / kCellH - 2;               // items sit 2 rows below the title (rows 5, 7, 9 ...; Command menu 7, 9 ...; the gap row below belongs to the item above)
    const int st = rowStep (n);
    if (menuTab == 6 && r % st != 0) return -1;                    // Command menu: the gap rows do not react (capture 12.12. 14:23)
    return r >= 0 && r / st < n ? r / st : -1;
}

int Ui::keyAt (int x, int y) const
{
    if (y < 24 * kCellH || selPatch) return -1;
    const int c = x / kCellW;
    if (c % 8 == 7) return -1;
    const int k = c / 8;
    return k < 5 ? k : -1;
}

// 88 keys A0 - C8, 8 px per white key
static const int kKbX = 112, kKbY = 159, kKbW = 416, kKbH = 16;
bool Ui::hasKeyboard() const { return (pageId == "PerfPlay1" && kbdOn) || pageId == "ListenDelete" || pageId == "PatchSplit" || pageId == "PartialCommon" || isQs(); }
bool Ui::onKeyboard (int x, int y) const { return hasKeyboard() && x >= 94 && x < 544 && y >= 144 && y < 184; }

int Ui::noteAt (int x, int y) const
{
    if (x < kKbX || x >= kKbX + kKbW || y < kKbY || y >= kKbY + kKbH) return -1;
    static const int whiteSemis[7] = { 0, 2, 4, 5, 7, 9, 11 };           // C D E F G A B
    const int w = (x - kKbX) / 8, off = (x - kKbX) % 8;                  // white key index from A0
    const int wi = w + 5;                                                // index counted from C-1 offset so that w = 0 is A0: A is white number 5 of an octave
    const int oct = wi / 7, n = wi % 7;
    int note = 12 + oct * 12 + whiteSemis[n];                            // C0 = 12
    if (y < kKbY + 8)                                                    // black keys (5 px wide, 8 px long) sit on the key borders
    {
        static const bool blackAfter[7] = { true, true, false, true, true, true, false };   // C# D# - F# G# A# -
        if (off >= 4 && blackAfter[n] && w < 51) return note + 1;
        if (off <= 1 && w > 0)
        {
            const int pn = (n + 6) % 7;
            if (blackAfter[pn]) return note - 1;
        }
    }
    return note;
}

std::string Ui::noteName (int note)
{
    static const char* nm[12] = { "C_", "C#", "D_", "D#", "E_", "F_", "F#", "G_", "G#", "A_", "A#", "B_" };
    return std::string (nm[note % 12]) + std::to_string (note / 12 - 1);
}

// ---------------------------------------------------------------------------------------------------- mouse
static const char* kAscRows[4] = { "1234567890-^\\", "qwertyuiop@[", "asdfghjkl;:]", "zxcvbnm,./_" };    // rows 14-17, first column 5 + row, 2 columns apart (measured on a screenshot)

// "D" of the proportional key/status labels in the photo: no serifs, 12 px wide
static void narrowD (Screen& s, int x, int y, Col c)
{
    s.fill (x + 2, y + 1, 10, 1, c); s.fill (x + 2, y + 6, 10, 1, c);
    s.fill (x + 2, y + 2, 4, 4, c);  s.fill (x + 10, y + 2, 4, 4, c);
}

// hover zones (photos: violet frame + status line): 0 overview, 1 strip top, 2 strip, 3 strip box, 4 bracket, 5 detail, 6/7 side boxes, 8 detail box
struct QlZ { int x, y, w, h, fx, fy, fw, fh; const char* st; };
static const QlZ kQlZ[10] = {
    { 30, 113, 465, 12, 30, 113, 465, 12, "Point/---" }, { 30, 125, 465, 6, 30, 126, 465, 5, "Play/Hold" }, { 30, 131, 465, 23, 30, 131, 465, 23, "Mark/Area" },
    { 10, 131, 15, 23, 10, 131, 15, 23, "Play/Hold" },   { 46, 154, 429, 4, 46, 155, 429, 3, "Play/Hold" }, { 46, 158, 429, 33, 46, 158, 429, 33, "Mark/Set" },
    { 30, 158, 16, 33, 30, 158, 15, 33, "\x91 / \x93" },  { 475, 158, 20, 33, 480, 158, 15, 33, "\x91 / \x93" }, { 10, 158, 15, 33, 10, 158, 15, 33, "Play/---" }, { 0, 0, 0, 0, 0, 0, 0, 0, "---/---" } };
static const QlZ kQlZn[10] = {                                                    // Sample menu page (new wave boxes): overview, box under it, wave strip, zoom box; the rest as above
    { 30, 113, 465, 13, 30, 113, 465, 13, "Point/---" }, { 30, 126, 465, 8, 30, 126, 465, 8, "Play/Hold" }, { 30, 139, 465, 14, 30, 139, 465, 14, "Mark/Area" },
    { 10, 139, 15, 14, 10, 139, 15, 14, "Play/Hold" },   { 46, 154, 429, 4, 46, 154, 429, 4, "Play/Hold" }, { 46, 158, 429, 33, 46, 158, 429, 33, "Mark/Set" },
    { 30, 158, 16, 33, 30, 158, 15, 33, "\x91 / \x93" },  { 475, 158, 20, 33, 480, 158, 15, 33, "\x91 / \x93" }, { 10, 158, 15, 33, 10, 158, 15, 33, "Play/---" }, { 30, 135, 465, 4, 30, 135, 465, 4, "Play/Hold" } };       // zone 9 = play bar of the strip box (user 11.12.: the box is split into play bar + wave; status GUESSED like zone 1)
static const QlZ* qlZt (bool qs) { return qs ? kQlZ : kQlZn; }
static const QlZ kQlZw[10] = {                                                   // enlarged view (W.Graph): the yellow boxes split like the normal view (user 11.12.); frames GUESSED from the yellow lines of the capture 09.12. 17:15
    { 30, 49, 582, 13, 30, 49, 582, 13, "Point/---" }, { 30, 62, 582, 8, 30, 62, 582, 8, "Play/Hold" }, { 30, 77, 582, 26, 30, 77, 582, 26, "Mark/Area" },
    { 10, 77, 16, 26, 10, 77, 16, 26, "Play/Hold" },   { 46, 113, 546, 5, 46, 113, 546, 5, "Play/Hold" }, { 46, 118, 544, 65, 46, 118, 546, 65, "Mark/Set" },
    { 30, 118, 16, 65, 30, 118, 16, 65, "\x91 / \x93" }, { 594, 118, 18, 65, 594, 118, 18, 65, "\x91 / \x93" }, { 10, 118, 16, 65, 10, 118, 16, 65, "Play/---" },
    { 30, 72, 582, 5, 30, 72, 582, 5, "Play/Hold" } };
int Ui::qlZoneW (int x, int y) const { for (int i = 9; i >= 0; --i) if (x >= kQlZw[i].x && x < kQlZw[i].x + kQlZw[i].w && y >= kQlZw[i].y && y < kQlZw[i].y + kQlZw[i].h) return i; return -1; }
int Ui::lsWField (int x, int y) const
{
    if (y >= 184 && y < 192) { if (x >= 16 && x < 128) return 20; if (x >= 14 * 16 && x < 19 * 16) return 21; if (x >= 20 * 16 && x < 25 * 16) return 22; if (x >= 26 * 16 && x < 31 * 16) return 23; if (x >= 32 * 16 && x < 39 * 16) return 25; return -1; }
    if (y >= 104 && y < 112) { if (x >= 22 * 16 && x < 29 * 16) return 100; static const int pc[6] = { 2, 5, 8, 11, 14, 17 }; for (int i = 0; i < 6; ++i) if (x >= pc[i] * 16 && x < (pc[i] + 2) * 16) return 101 + i; }
    return -1;
}
int Ui::stereoPartner (int q) const
{
    if (q < 0 || q >= (int) mem().samples.size()) return -1;
    const std::string nm = mem().samples[(size_t) q].name; if (nm.size() < 3) return -1;
    const char e = nm[nm.size() - 1]; if ((nm[nm.size() - 2] != '-' && nm[nm.size() - 2] != '\x7f') || (e != 'L' && e != 'R')) return -1;       // the unit stores the dash as code 0x7F (disk L701_2: "Ind Sn \x7fL" / "\x7fR")
    const std::string want = nm.substr (0, nm.size() - 1) + (e == 'L' ? 'R' : 'L');
    for (int i = 0; i < (int) mem().samples.size(); ++i) if (i != q && mem().samples[(size_t) i].words > 0 && mem().samples[(size_t) i].name == want) return i;
    return -1;
}
void Ui::lsStereoToggle()                                                      // F1 Stereo/Mono (manual Advanced p.3-49): Stereo = the -L and -R samples are edited together; a mono sample without -L/-R cannot be edited in Stereo mode
{
    qlStereo = ! qlStereo;                                                      // the label always switches; editing a sample without partner in Stereo mode is blocked in qlEdit (manual p.3-49)
}
std::string Ui::statusButtons() const
{
    { int a, sx, sy; if (symKind (mx, my, a, sx, sy)) return "List/Name"; }
    if (pageId == "LoadWave" && overlay == Overlay::None) { const int r = wvRowAt (mx, my); if (r == 5) return "Select/-"; if (r == 8 || r == 19 || r == 20) return "Name/---"; if (r > 8) return "Dec/Inc"; const int k = keyAt (mx, my); if (k == 0) return "Open/---"; if (k == 2) return "Load/---"; }
    if (inWaveLike() && plZone == 15) return "---/Stop";
    if (opBoxAt (mx, my)) return "Play/---";                                                              // capture 13.12. 13:52
    if (inWaveLike() && ! tsSearch && overlay == Overlay::None && loopSample() >= 0 && (my / kCellH == 4 || my / kCellH == 6 || my / kCellH == 10) && mx / kCellW >= 9 && mx / kCellW < 30) return "Dec/Inc";      // source name (capture 11:44)
    if (inWaveLike() && overlay == Overlay::None && loopSample() >= 0) { int g = 0; const int z = inZone (mx, my, g); if (z == 1) return "Play/Hold"; if (z == 3) return "Play/Hold"; if (z == 0 || z == 2) return "---/---"; }
    if (onSampSym (mx, my)) return "List/Name";                                                         // List/Name switch (manual Ver.2 p.3-4, photo Sampling): the same on every sample page (Rule 4)
    if (pageId == "LoopSmooth" && lsWide && ! qsLoop && overlay == Overlay::None && loopSample() >= 0)       // enlarged view: zones like the normal view, fields Dec/Inc (Rule 4, user 11.12.)
    {
        const int zw = qlZoneW (mx, my); if (zw >= 0) return kQlZw[zw].st;
        const int fw = lsWField (mx, my); if ((fw >= 20 && fw <= 25) || fw == 100) return "Dec/Inc";
    }
    if (tsLike() && plZone == 14) return "---/Stop";                                    // while playing (capture 15:35), before any field under the pointer
    { int c0 = 0, nn = 0; long st = 1; if (pageId == "AutoTrunNorm" && atnNumGroup (mx, my, c0, nn, st)) return "Dec/Inc"; }
    if (pageId == "DiskConvert" && overlay == Overlay::None && akaiOn()) { const int f = akaiFieldAt (mx, my); if (f == 1 || f == 2) return "Dec/Inc"; if (f >= 100) return "Mark/Sel"; }
    { int r = 0, c0 = 0, nn = 0; long st = 1; if (tsGroup (mx, my, r, c0, nn, st)) return "Dec/Inc"; }
    { int r = 0, c0 = 0, nn = 0; long st = 1; if (trGroup (mx, my, r, c0, nn, st)) return "Dec/Inc"; }
    { int id = 0, r = 0, c0 = 0, nn = 0; long st = 1; if (inGroup (mx, my, id, r, c0, nn, st)) return "Dec/Inc"; }
    if (onTrDetail (mx, my)) return "Mark/Set";
    if (bcField (mx, my)) return "Dec/Inc";
    if (rcField (mx, my)) return "Dec/Inc";
    if (ceField (mx, my)) return "Dec/Inc";
    if (dfField (mx, my)) return "Dec/Inc";
    if (tsYAt (mx, my) || tsXAt (mx, my) || wgFieldAt (mx, my)) return "Dec/Inc";
    if (tsLAt (mx, my)) return "Dec/Inc";
    if (tsPointAt (mx, my) >= 0) return "Set/Sel";                                                       // edit point: left Set (= Current Point), right Sel (like the Loop page labels)                                                               // capture 12.12. 13:33: pointer on L -> Dec/Inc
    if (tsField (mx, my)) return tsField (mx, my) == 3 ? "Dec/Inc" : "Dec/Inc";
    if (pageId == "TimeStretch" && overlay == Overlay::None && keyAt (mx, my) == 4) return "Execute/-";                       // Exec on the Param page, Param on the enlarged view (capture 12.12. 13:29)
    if (tsLike() && overlay == Overlay::None && loopSample() >= 0 && mx >= 32 * kCellW && mx < 39 * kCellW && my / kCellH == (tsSearch ? 23 : 16)) return "Dec/Inc";      // Fast / Norm1 like the Loop page (Rule 5)
    if (tsLike() && plZone == 14) return "---/Stop";                                                          // capture 15:35 (while playing)
    if (tsLike() && overlay == Overlay::None && ! tsSearch && loopSample() >= 0 && my >= 158 && my < 191)         // device capture 15:26 (pointer in the detail of the Param page): Mark/Set; scroll boxes beside it like the Loop page
    { if (mx >= 46 && mx < 475) return "Mark/Set"; if ((mx >= 30 && mx < 46) || (mx >= 475 && mx < 495)) return "\x91 / \x93"; if (mx >= 10 && mx < 26) return "Play/---"; }       // capture 15:30: left box of the detail = Play/---
    if (tsLike() && overlay == Overlay::None && ! tsSearch && loopSample() >= 0 && mx >= 30 && mx < 495)      // zones like the Loop page (Sample menu variant); "Mark/Area" confirmed by capture 16:37, the others taken over (Rule 4)
    { const WaveGeo g = wg(); if (my >= g.st0 && my < g.st1) return "Mark/Area"; if (my >= g.pb0 && my < g.pb1) return "Play/Hold"; if (my >= g.ov0 && my < g.ov1) return "Point/---"; if (my >= 154 && my < 158 && mx >= 46 && mx < 475) return "Play/Hold"; }
    if (tsLike() && overlay == Overlay::None && ! tsSearch && loopSample() >= 0 && my >= wg().lb0 && my < wg().lb1 && mx >= 10 && mx < 26) return "Play/Hold";     // left box of the strip: Play/Hold like the Loop page (user 12.12.)
    if (tsLike() && tsSearch && overlay == Overlay::None && loopSample() >= 0)          // enlarged view: status of every yellow box like the Param page / Loop W.Graph (user 12.12.)
    {
        const WGeoW G = wgw();
        if (mx >= 30 && mx < 611 && my >= G.ov0 && my < G.ov1) return "Point/---";
        if (mx >= 30 && mx < 611 && my >= G.pb0 && my < G.pb1) return "Play/Hold";
        if (mx >= 30 && mx < 611 && my >= G.st0 && my < G.st1) return "Mark/Area";
        if (mx >= 10 && mx < 25 && my >= G.lb0 && my < G.lb1) return "Play/Hold";
        if ((pageId == "Insert" || pageId == "Mixing" || pageId == "Combine") && my / kCellH == 4 && mx / kCellW >= 32 && mx / kCellW < 39) return "Dec/Inc";       // Target Source1 / Source2 (GUESS)
        if (mx >= 46 && mx < 592 && my >= 113 && my < 118) return "Play/Hold";
        if (mx >= 46 && mx < 592 && my >= 118 && my < 183) return "Mark/Set";
        if (my >= 118 && my < 183 && ((mx >= 30 && mx < 45) || (mx >= 594 && mx < 612))) return "\x91 / \x93";
        if (mx >= 10 && mx < 25 && my >= 118 && my < 183) return "Play/---";
    }
    if (tsLike() && tsSearch && tsZoomOn && mx >= 48 && mx < 590 && my >= 119 && my < 182) return "Mark/Set";            // photo 8e3aa137 (pointer in the detail curve; function GUESSED/open)
    if (pageId == "AutoTrunNorm" && overlay == Overlay::None && my >= 7 * kCellH && my < 23 * kCellH && atnOnRow (mx, my)) return "Mark/---";          // like the other mark lists
    if (atnOnMode (mx, my) || atnOnFade (mx, my)) return "Dec/Inc";
    if (onOrigKey (mx, my)) return "Dec/Inc";
    if (pageId == "LoopSmooth" && overlay == Overlay::None && onSampName (mx, my) && mx >= 16 && mx < 352) return "Dec/Inc";          // capture 09.12. 15.44: pointer on the sample line
    if (pageId == "LoopSmooth" && overlay == Overlay::None) { const int z = qlZone (mx, my); if (z < 0 && ! qsLoop && (loopSample() >= 0 || (qlField (mx, my) >= 20 && qlField (mx, my) <= 25)) && qlField (mx, my) >= 0) { const int fq = qlField (mx, my); return fq == 30 ? "Select/-" : fq >= 40 && fq < 45 ? "Search\x91/\x93" : fq >= 70 && fq < 75 ? "Set/Sel" : "Dec/Inc"; } return z >= 0 ? qlZt (qsLoop)[z].st : "---/---"; }       // photo 08.12.: over a value field; 09.12.: Start label Select/-, arrow Set/Sel, "*" Search (arrow glyphs GUESSED)       // Search text + left/right arrow glyphs (\x91/\x93) seen on the capture 14.40.40 (pointer on "*"); GUESS 09.12.: hover/status of the right-hand fields also WITHOUT a sample is not seen on the unit
    if (pageId == "Sampling" && sampSt == SampSt::Working && keyAt (mx, my) < 0 && ! ascii && ! selSample) return rec->state() == Recorder::Rec ? "Mark/Stop" : "---/Cancel";
    if (ascii)
    {
        const int r = my / kCellH, c = mx / kCellW;
        if (r >= 14 && r <= 17) for (int i = 0; kAscRows[r - 14][i]; ++i) if (c == 5 + (r - 14) + 2 * i) return "Type/Shft";
        if (mx >= 56 && mx < 584 && my >= 76 && my < 164) return "---/Shft";          // photo 15a7c8ed (pointer on the title bar): inside the window, not on a key (other places inside GUESSED the same)
        return "Exit/Exit";
    }
    if (selPatch)
    {
        const int r = my / kCellH;
        if (mx >= 7 * kCellW && mx < 40 * kCellW && r >= 8 && r < 21) return "Sel/Name";
        if (my >= 173 && my < 187 && ((mx >= 122 && mx < 214) || (mx >= 234 && mx < 358) || (mx >= 378 && mx < 502) || (mx >= 522 && mx < 614))) return "Execute/---";
        return "Exit/Exit";
    }
    if (selSample) return "Exit/Exit";
    if (ldSt == LdSt::Please) return "Cancel/---";
    if (svSt == SvSt::PleaseDisk1) return "Cancel/-";                                               // photo 18.12. 13:44
    if (svSt == SvSt::SameName) { const int b = svSnButton (mx, my); return b == 1 ? "Yes/---" : b == 2 ? "No/---" : b == 3 ? "Cancel/---" : "---/---"; }
    if (pageId == "DiskSave" && overlay == Overlay::None && svSt == SvSt::Idle && hdSaveMode() && mx >= 6 * kCellW && mx < 22 * kCellW && my >= 8 * kCellH && my < 24 * kCellH) return "Mark/---";
    if (ldDialog()) { const int b = ldButton (mx, my); return b == 1 ? "Yes/---" : b == 2 ? "No/---" : b == 3 ? "Cancel/---" : "---/---"; }
    if (pageId == "DiskLoad" && ldSt == LdSt::Idle && overlay == Overlay::None && keyAt (mx, my) == 2) return "Execute/-";
    if (svDialog()) { const int b = svButton (mx, my); if (svSt == SvSt::CantExec) return b == 1 ? "OK/---" : "---/---"; return b == 1 ? "Yes/---" : b == 2 ? "No/---" : "---/---"; }
    if (svBusy() || sysDump) return "---/---";
    if (pageId == "DiskSave" && overlay == Overlay::None && mx < 22 * kCellW && mx >= 6 * kCellW && my >= 8 * kCellH && my < 24 * kCellH) return "Mark/---";
    if (overlay == Overlay::FileInfo)
    {
        int rx, ry, rw, rh; menuRect (rx, ry, rw, rh);
        if (onInfoArrows (mx, my)) return "\x91 / \x93";
        return mx >= rx && mx < rx + rw && my >= ry && my < ry + rh ? "---/---" : "Exit/Exit";
    }
    if (overlay == Overlay::SelectDrive) return brkAt (mx, my) >= 0 ? "Dec/Inc" : hoverIdx >= 0 && hoverIdx < 10 ? "Sel/Name" : "Exit/Exit";
    if (overlay == Overlay::SelectVolId && hoverIdx >= 0 && hoverIdx < (int) volIds().size() && pageId == "SysVolID") return "Sel/Del";          // photo (System Volume ID)
    if (overlay == Overlay::SelectTarget || overlay == Overlay::SelectVolId) { int rx, ry, rw, rh; menuRect (rx, ry, rw, rh); return hoverIdx >= 0 ? "Select/-" : mx >= rx && mx < rx + rw && my >= ry && my < ry + rh ? "---/---" : "Exit/Exit"; }
    if (overlay == Overlay::PartMap) { int rx, ry, rw, rh; menuRect (rx, ry, rw, rh); return hoverIdx >= 0 ? "Dec/Inc" : mx >= rx && mx < rx + rw && my >= ry && my < ry + rh ? "---/---" : "Exit/Exit"; }
    if (overlay == Overlay::SoloMute) { int rx, ry, rw, rh; menuRect (rx, ry, rw, rh); return hoverIdx >= 64 ? "Execute/-" : hoverIdx >= 0 ? "Select/-" : mx >= rx && mx < rx + rw && my >= ry && my < ry + rh ? "---/---" : "Exit/Exit"; }
    if (overlay == Overlay::Init && ! initVolInfo) { const int i = hoverIdx; if (i >= 100 && i <= 102) return "Select/-"; if (i == 110) return "Dec/Inc"; if (i >= 0) return "Mark/---"; return "---/---"; }      // capture 14:13: buttons Select/-; rows / TG GUESS 12.12.
    if (overlay == Overlay::TabMenu && menuTab == 6 && hoverIdx < 0)                                // Command menu, pointer not on an entry: inside "---/---" (capture 12.12. 14:23), outside "Exit/Exit" (photos 15.12.)
    { int rx, ry, rw, rh; menuRect (rx, ry, rw, rh); return mx >= rx && mx < rx + rw && my >= ry && my < ry + rh ? "---/---" : "Exit/Exit"; }
    if (qsFieldAt (mx, my) >= 0) return "Dec/Inc";
    if (overlay == Overlay::Cmd && cmdKind == 3 && ! cmdAsk && (hoverIdx == 40 || hoverIdx == 41)) return "List/Name";   // photo 16:57
    if (overlay == Overlay::Cmd && cmdKind == 3 && cmdAsk) return hoverIdx == 100 ? "Yes/---" : hoverIdx == 102 ? "No/---" : "---/---";   // photos 16:49
    if (overlay == Overlay::Cmd && cmdKind >= 2 && hoverIdx < 0) { int rx, ry, rw, rh; menuRect (rx, ry, rw, rh); if (mx < rx || mx >= rx + rw || my < ry || my >= ry + rh) return "Exit/Exit"; }   // photo 16:50: outside the window
    if (overlay == Overlay::Cmd && cmdKind == 2 && hoverIdx >= 20 && hoverIdx < 30) return "Set/---";     // photo 16:34 (arrow of [Set])
    if (overlay == Overlay::Cmd && cmdKind == 1) return hoverIdx == 100 ? "Yes/---" : hoverIdx == 102 ? "No/---" : "---/---";     // photos 16:14
    if (overlay == Overlay::Cmd) return hoverIdx >= 100 ? "Select/-" : cmdKind == 3 && hoverIdx >= 0 ? "Dec/Inc" : hoverIdx >= 0 ? "Select/-" : "---/---";
    if (overlay == Overlay::Jump) return hoverIdx >= 0 ? "Jump/---" : "Exit/Exit";                   // photos 13:09
    if (overlay == Overlay::Mark) { if (markAsk >= 0) { const int b = markButton (mx, my); return b == 1 ? "Yes/---" : b == 2 ? "No/---" : "---/---"; } return hoverIdx >= 0 ? "Set/---" : "Exit/Exit"; }   // photos 13:07 / 13:08
    if (overlay != Overlay::None) return hoverIdx >= 0 ? "Open/---" : "Exit/Exit";
    if (pageId == "ChannelConv" && overlay == Overlay::None) { if (cuFieldAt (mx, my) >= 0) return "Dec/Inc"; if (keyAt (mx, my) == 1 || keyAt (mx, my) == 2) return "Execute/-"; }
    if (pageId == "ChannelConv" && overlay == Overlay::None && cuFieldAt (mx, my) == 35) return "Prev/Next";
    if (modMonPageAt (mx, my) || sysPageAt (mx, my) >= 0) return "Prev/Next";
    if (pageId == "QuickLoad" && overlay == Overlay::None) { if (qlTargetAt (mx, my)) return "Dec/Inc"; if (qlRowAt (mx, my) >= 0) return "Mark/Sel"; const int k = keyAt (mx, my); if (k == 0) return "Select/-"; if (k == 2 || k == 3 || k == 4) return "Execute/-"; }
    if (pageId == "QLoadSel" && overlay == Overlay::None) { if (qlRowAt (mx, my) >= 0) return "Select/-"; if (keyAt (mx, my) == 4) return "Execute/-"; }
    if (pageId == "MidiMonitor" && overlay == Overlay::None) { const int f = mmFieldAt (mx, my); if (f == 3) return "Prev/Next"; if (f >= 0) return "Dec/Inc"; if (keyAt (mx, my) == 0 || keyAt (mx, my) == 2) return "Execute/-"; }
    if (pageId == "CopyMidiEQ" && overlay == Overlay::None) { const int f = cmFieldAt (mx, my); if (f == 3) return "Prev/Next"; if (f == 2) return "Dec/Inc"; if (f >= 0) return "Mark/---"; if (keyAt (mx, my) == 2) return "Execute/-"; if (keyAt (mx, my) == 0) return "Select/-"; }
    if (dlAt (mx, my) >= 0) return "Mark/---";
    if (pageId == "ListenDelete" && overlay == Overlay::None && dlRun && keyAt (mx, my) == 2) return "Execute/-";
    if (eqFieldAt (mx, my) >= 0 || mfFieldAt (mx, my) >= 0) return "Dec/Inc";      // video: Open/--- over an item, Exit/Exit elsewhere
    if (tabAt (mx, my) >= 0) return "Open/---";
    const int f = fieldAt (mx, my);
    if (f == 1) return "Mark/Info";
    if (f == 2) return "Open/---";
    if (f >= 0) return "---/---";
    if (onKeyboard (mx, my)) return pageId == "PatchSplit" ? "Point/Sel" : "Play/---";
    if (keyAt (mx, my) >= 0) return "Exec/---";
    if (isQs() && overlay == Overlay::None && onPartialName (mx, my) == false && ! onKeyboard (mx, my)) return "--/MIDISel";      // photo: the neutral area shows --/MIDISel
    if (pageId == "SysVolID") { const int f = envFieldAt (mx, my); if (f >= 260 && f <= 264) return "Mark/---"; if (f == 266) return "List/---"; if (f == 265) return "Open/---"; }          // photo: Mark/---; List / Open guessed
    if (onPartialName (mx, my) || envFieldAt (mx, my) >= 0 || onPerfNumber (mx, my)) return "Dec/Inc";
    if (onEnvGraph (mx, my)) return "Point/---";
    if (sliderAt (mx, my) >= 0) return "Drag/---";
    if (onPartSym (mx, my) >= 0 || onPerfSym (mx, my)) return "List/Name";
    if (pageId == "PerfPlay1" && (onDisplayPart (mx, my) || onPartNum (mx, my) || (my >= 56 && my < 120))) return "Dec/Inc";
    if (onSampSym (mx, my) || onPartSym (mx, my) >= 0) return "List/Name";
    if (onSampName (mx, my) && mx >= 16 && mx < 352) return "Dec/Inc";
    if ((pageId == "DiskLoad" || pageId == "DiskUtility") && onDiskCd (mx, my)) return "List/---";
    if (pageId == "DiskLoad" && diskRowAt (mx, my) >= 0) return "Mark/Info";
    if (pageId == "PatchSplit") return "--/MIDISet";
    return "---/---";
}

int Ui::diskRowAt (int x, int y) const
{
    if (diskCd < 0 || x < 6 * kCellW || x >= 22 * kCellW || y < 8 * kCellH || y >= 24 * kCellH) return -1;
    const int r = y / kCellH - 8 + diskTop;
    return r < (int) driveList()[(size_t) diskCd].files.size() ? r : -1;
}

bool Ui::onInfoArrows (int x, int y) const { return overlay == Overlay::FileInfo && x >= 441 && x < 501 && y >= 141 && y < 155; }

bool Ui::onDiskCd (int x, int y) const { return (pageId == "DiskLoad" || pageId == "DiskSave" || pageId == "DiskUtility" || pageId == "DiskSaveSys" || pageId == "DiskOptimize" || pageId == "DiskConvert") && x >= 23 * kCellW && x < 39 * kCellW && y >= 5 * kCellH && y < 6 * kCellH; }

std::vector<int> Ui::markedSrc() const
{
    std::vector<int> r;
    if (diskCd < 0) return r;
    const auto dl = driveList();
    if (diskCd >= (int) dl.size()) return r;
    const auto& f = dl[(size_t) diskCd].files;
    for (int i = 0; i < (int) f.size(); ++i) if (diskMarks.get (i)) r.push_back (f[(size_t) i].src >= 0 ? f[(size_t) i].src : i);
    return r;
}

void Ui::markAll (bool on)
{
    const int n = diskCd < 0 ? 0 : (int) driveList()[(size_t) diskCd].files.size();
    if (on) diskMarks.setAll (n); else diskMarks = 0;
}

bool Ui::hidesPointer() const
{
    if (mx < 0 || my < 0) return false;
    if (bootStage > 0) { const int l = bootLine (mx, my); return bootStage == 1 && (l == 0 || l == 1); }      // start screen: the cross disappears only over the two entries (S-550 / S-760), nowhere else (user 12.12.; before, the fields of the hidden Play page hid it)
    if (overlay != Overlay::None) return hoverIdx >= 0 || brkAt (mx, my) >= 0 || markButton (mx, my) > 0;
    if (eqFieldAt (mx, my) >= 0 || mfFieldAt (mx, my) >= 0 || dlAt (mx, my) >= 0 || cuFieldAt (mx, my) >= 0 || cmFieldAt (mx, my) >= 0 || mmFieldAt (mx, my) >= 0 || ((pageId == "QuickLoad" || pageId == "QLoadSel") && overlay == Overlay::None && (qlTargetAt (mx, my) || qlRowAt (mx, my) >= 0))) return true;
    { int a, sx, sy; if (symKind (mx, my, a, sx, sy)) return true; }                // List/Name switch: the cross disappears (as on Perform Play / Sampling)
    if (inWaveLike() && ! tsSearch && overlay == Overlay::None && ! selSample && ! ascii && loopSample() >= 0 && (my / kCellH == 4 || my / kCellH == 6 || my / kCellH == 10) && mx / kCellW >= 9 && mx / kCellW < 30) return true;   // name bar (capture 11:44: no cross)
    if (selPatch && ! ascii) return statusButtons() != "Exit/Exit";                  // Select Patch: no pointer over a row or a button (photos 09.12.)
    if (pageId == "DiskLoad" && overlay == Overlay::None && ldSt == LdSt::Idle)          // Disk Load: no cross over a file row (Volume / Patch ... of the target) and over TG / ID / CD (user 19.12. 16:51, rule "every editable entry")
    { if (diskRowAt (mx, my) >= 0 || onDiskCd (mx, my) || (my / kCellH == 5 && ((mx >= 16 && mx < 144) || (mx >= 176 && mx < 288)))) return true; }
    if (pageId == "DiskSave" && hdSaveMode() && overlay == Overlay::None && svSt == SvSt::Idle)    // Disk Save to the hard disk: the same for its list (rule 4)
    { const int r = my / kCellH - 8 + svTop; if ((mx >= 6 * kCellW && mx < 22 * kCellW && my >= 8 * kCellH && my < 24 * kCellH && r < (int) svHdList().size()) || onDiskCd (mx, my) || (my / kCellH == 5 && ((mx >= 16 && mx < 144) || (mx >= 176 && mx < 288)))) return true; }
    if (ldDialog()) return ldButton (mx, my) > 0;                                     // Confirmation (Clear Internal Memory ?): no cross over Yes / No / Cancel (user 15.12.)
    if (svDialog()) return svButton (mx, my) > 0;
    if (initAsk) { static const int bx[2] = { 202, 314 }, bw[2] = { 92, 76 }; for (int k = 0; k < 2; ++k) if (mx >= bx[k] && mx < bx[k] + bw[k] && my >= 125 && my < 139) return true; return false; }
    if (ascii || selSample || selPatch) return false;
    if (isSysPrm() && envFieldAt (mx, my) >= 0) return true;
    if ((pageId == "PatchCommon" || pageId == "PatchControl") && patchHave()) { const int pf = envFieldAt (mx, my); if (pf >= 0 && pf != 14) return true; }
    const bool sampBusy = pageId == "Sampling" && sampSt != SampSt::Idle;
    const int f = fieldAt (mx, my);
    const bool fieldLive = f == 0 || (f >= 1 && ! sampBusy && ! (f == 3 && (pageId == "DiskLoad" || pageId == "DiskSave" || pageId == "SysLDSV")));
    int g0 = 0, gn = 0; long gs = 1;
    const bool numLive = (pageId == "LoopSmooth" && qlField (mx, my) >= 0 && (loopSample() >= 0 || (qlField (mx, my) >= 20 && qlField (mx, my) <= 25))) || smpNumGroup (mx, my, g0, gn, gs);          // a value / digit pair is highlighted (or being changed): no cross
    { int r = 0, c0 = 0, nn = 0; long st = 1; if (trGroup (mx, my, r, c0, nn, st)) return true; }                                  // photo 5af9e451: no pointer cross over a digit pair
    // rule (user, 08.12.): over EVERY editable entry the cross disappears
    bool editable = onDisplayPart (mx, my) || onPerfSym (mx, my) || onPerfNumber (mx, my) || onPartialName (mx, my) || onSampName (mx, my) || onOrigKey (mx, my) || envFieldAt (mx, my) >= 0
                 || (tsLike() && overlay == Overlay::None && loopSample() >= 0 && mx >= 32 * kCellW && mx < 39 * kCellW && my / kCellH == (tsSearch ? 23 : 16))      // Fast / Norm1: no cross (Rule 5)
                 || rcField (mx, my) || bcField (mx, my) || ceField (mx, my) || dfField (mx, my) || tsField (mx, my) || tsYAt (mx, my) || tsXAt (mx, my) || wgFieldAt (mx, my) || tsLAt (mx, my) || tsPointAt (mx, my) >= 0
                 || (pageId == "AutoTrunNorm" && (atnOnMode (mx, my) || atnOnFade (mx, my) || atnOnRow (mx, my) || [&] { int c0 = 0, nn = 0; long st = 1; return atnNumGroup (mx, my, c0, nn, st); }()));
    { int id = 0, r = 0, c0 = 0, nn = 0; long st = 1; if (inGroup (mx, my, id, r, c0, nn, st)) editable = true; }
    if (qsFieldAt (mx, my) >= 0) editable = true;
    if ((pageId == "Insert" || pageId == "Mixing") && overlay == Overlay::None && loopSample() >= 0 && opSt == 0 && (my / kCellH == 6 || my / kCellH == 10) && mx / kCellW >= 9 && mx / kCellW < 33) editable = true;      // source name
    if (pageId == "PerfPlay1" && overlay == Overlay::None && partsOn() && ! selSample && ! ascii && my >= 7 * kCellH && my < (7 + (kbdOn ? 8 : 16)) * kCellH && partField (mx) >= 0 && keyAt (mx, my) < 0) editable = true;   // Play page: channel, patch, Lev, Pan, Out of a part
    return (tabAt (mx, my) >= 0 && tabLive()) || keyLive (keyAt (mx, my)) || fieldLive || onSampSym (mx, my) || onPartSym (mx, my) >= 0 || numLive || editable;
}

bool Ui::mouseMove (int x, int y)
{
    if (plZone >= 0) { mx = x; my = y; if (plMode != 0) { plUpdate (x, y); plSend (true); } return true; }                 // dragging changes the speed live (manual p.4-8)
    const int pm = mx, pmy = my, ph = hoverIdx;
    mx = x; my = y;
    if (bootStage > 0) return bootLine (pm, pmy) != bootLine (x, y);          // start screen: only the hover colour of an entry changes
    if (ceDrag) { ceDragTo (x, y); return true; }
    if (tsDrag && loopSample() >= 0) { const long p = tsPosAt (x); tsDa = std::min (tsAnc, p); tsDb = std::max (tsAnc, p); return true; }       // confirmed by the user 11.12. 16:46: red while dragging (strip box 2 only); From/To stay
    if (qlDrag && loopSample() >= 0) { const long w = std::max (1L, mem().samples[(size_t) loopSample()].words); const long p = lsWide ? lsWideStripPos (mem().samples[(size_t) loopSample()], x) : qlPosAt (x, w); qlDa = std::min (qlAnc, p); qlDb = std::max (qlAnc, p); return true; }      // user 10.12.: while dragging only the strip changes (red), the detail wave stays until the button is released
    if (envDrag >= 0 || sliderDrag >= 0) { envDragTo (x, y); return true; }
    hoverIdx = overlay != Overlay::None ? itemAt (x, y) : -1;
    if (overlay == Overlay::SelectVolId && hoverIdx >= 0 && hoverIdx < (int) volIds().size()) idHot = hoverIdx;                   // the list cursor: Make takes this ID
    hoverKey = keyAt (x, y);
    hovPart = pageId == "PerfPlay1" && overlay == Overlay::None && partsOn() && ! selSample && ! ascii && y >= 7 * kCellH && y < (7 + (kbdOn ? 8 : 16)) * kCellH && keyAt (x, y) < 0 ? y / kCellH - 7 + topPart() : -1;       // mouse over a part = marked (no click needed)
    if (heldNote >= 0 && onKeyboard (x, y))                           // glissando: dragging over the keys
    {
        const int n = noteAt (x, y);
        if (n >= 0 && n != heldNote) { if (onNote) { onNote (heldCh, heldNote, false); onNote (heldCh, n, true); } heldNote = n; return true; }
    }
    return ph != hoverIdx || (pm != mx || pmy != my);                 // the pointer cross and the status line follow the mouse
}

void Ui::releaseNote() { if (heldNote >= 0 && onNote) onNote (heldCh, heldNote, false); heldNote = -1; }

static const long kZoomStr[4] = { 1, 3, 6, 13 };                                                    // words per column of Zoom X 1..4 (Loop page)
bool Ui::tsDetWin (long& start, long& stride) const
{
    if (! tsZoomOn || tsCur < 0) return false;
    if (tsHas) { const long nc = tsSearch ? 271 : 213; start = tsAa; stride = std::max (1L, (tsAb - tsAa + nc - 1) / nc); return true; }      // enlarged view (W.Graph): 271 columns              // marked area: the detail shows exactly this area (like the Loop page)
    const long nc = tsSearch ? 271 : 213;
    if (tsZx >= 4) { const int q = loopSample(); const long n = q >= 0 ? std::max (1L, (long) mem().samples[(size_t) q].pcm.size()) : 1; stride = std::max (1L, (n + nc - 1) / nc); start = 0; return true; }   // Max: the whole wave
    stride = kZoomStr[std::max (0, tsZx)]; start = tsCur - (nc / 2) * stride; return true;          // Zoom X decides the words per column (Mixing capture 13.12. 11:46: Y 3 with 1 word per column; Bit Convert capture 13:55: ~4); the Current Point in the middle (GUESS)
}

long Ui::tsPosAt (int x) const
{
    const auto& sm = mem().samples[(size_t) loopSample()];
    const double spc = (double) std::max (1L, sm.blocks * 4608L) / (tsSearch ? 294.1 : wg().cols);      // enlarged view: scale of its strip
    return std::max (0L, (long) ((double) ((std::max (32, x) - 32) / 2) * spc));
}

bool Ui::mouseUp()
{
    if (ceDrag) { ceDrag = 0; return true; }
    if (plZone >= 0) { plStop(); return true; }                                                       // release: playback ends, the red line stays
    if (tsDrag) { tsDrag = false; if (tsDb > tsDa && loopSample() >= 0) { tsHas = true; tsAa = tsDa; tsAb = tsDb; tsCur = std::min<long> ((long) mem().samples[(size_t) loopSample()].pcm.size() - 1, tsDa + (tsZoomY == 0 ? 67L : 53L * 11)); tsZoomOn = true; } else tsHas = false; return true; }       // capture 16:41: after the drag the area stays cyan (blue wave) in the strip; detail starts at the area start
    if (qlDrag)                                                                                          // release: the marked area becomes valid now (detail wave and zoom window follow)
    {
        qlDrag = false;
        if (qlDb > qlDa) { qlAa = qlDa; qlAb = qlDb; qlHas = true; qlZoomed = false; if (! qsLoop) lsGraph = true; } else { qlHas = false; qlZoomed = false; }       // a click without moving drops the area
        return true;
    }
    if (envDrag >= 0 || sliderDrag >= 0) { envDrag = sliderDrag = -1; return true; }
    const bool ch = heldNote >= 0;
    releaseNote();
    return ch;
}

bool Ui::mouseLeave()
{
    envDrag = sliderDrag = -1; ceDrag = 0;
    releaseNote();
    const bool ch = mx >= 0;
    mx = my = -1; hoverIdx = -1; hoverKey = -1; hovPart = -1;
    return ch;
}

bool Ui::mouseDown (int x, int y, int dir)
{
    mx = x; my = y;
    if (bootStage == 1)                                   // start screen: a click on an entry goes straight to the Play page of that system
    {
        const int l = bootLine (x, y);
        if (l < 0 || l > 1) return false;
        bootStage = 0;
        if (l == 1) { go ("PerfPlay1"); initialLoad(); }
        if (onSystem) onSystem (l == 1 ? 1 : 0);
        return true;
    }
    if (bootStage > 0) { bootStage = bootStage >= 3 ? 0 : bootStage + 1; if (bootStage == 0) initialLoad(); return true; }
    if (onPanelKey && dir <= 0 && overlay == Overlay::None && ! ascii && ! selSample) { const int fk = keyAt (x, y); if (fk >= 0) onPanelKey (0x0107 + fk); }   // forwarded to the real S-760 (remote mode); the emulator reacts as usual
    if (ascii) return asciiClick (x, y, dir);
    if (selSample) return selectClick (x, y, dir);
    if (dir > 0 && overlay != Overlay::None && overlay != Overlay::Cmd && ! (overlay == Overlay::Init && (initAsk || initVolInfo)) && ! (overlay == Overlay::Mark && markAsk >= 0))
    {                                                                                           // user 17:03: windows close with a right click OUTSIDE the window
        int rx, ry, rw, rh;
        if (menuRect (rx, ry, rw, rh))
        {
            if (x < rx || x >= rx + rw || y < ry || y >= ry + rh) { overlay = Overlay::None; hoverIdx = -1; return true; }
            const bool field = ((overlay == Overlay::PartMap || overlay == Overlay::Init) && itemAt (x, y) >= 0)          // fields that use the right button (Inc)
                            || (overlay == Overlay::SelectDrive && cdDiscAt (x, y) >= 0) || (overlay == Overlay::FileInfo && onInfoArrows (x, y));
            if (! field) return true;                                                           // inside, elsewhere: nothing (user 17:04)
        }
    }
    if (recPage() && dir <= 0 && keyAt (x, y) == 3) { recRestore(); return true; }                     // F4 Recover on every Sample page (user 14.12. 10:24)
    if (tsLike() && overlay == Overlay::None && tsSearch && tsSt == 0 && loopSample() >= 0 && ! mem().samples[(size_t) loopSample()].pcm.empty())      // enlarged view (W.Graph, capture 12.12. 13:14): the same functions as on the Param page, zones of this view (user 12.12.)
    {
        const auto& sm = mem().samples[(size_t) loopSample()]; long w0 = 0, wst = 1; const bool dOn = tsDetWin (w0, wst);
        const bool inX = x >= 30 && x < 611;
        { int sd = 0; if (scrollAt (x, y, sd)) { scrollDown (sd, dir); return true; } }                // move boxes beside the detail
        { const int w = tsPointAt (x, y); if (w >= 0) { tsPointClick (w, dir); return true; } }        // [From] / [To]: left = set to the Current Point, right = Current Point to the point (manual p.4-7)
        const WGeoW G = wgw();
        if ((pageId == "Insert" || pageId == "Mixing" || pageId == "Combine") && y / kCellH == 4 && x / kCellW >= 32 && x / kCellW < 39) { inTarget ^= 1; tsCur = -1; tsHas = false; tsTime = -1; tsZoomOn = false; return true; }   // Target: Source1 <-> Source2 (GUESS)
        if (inX && y >= G.ov0 && y < G.ov1 && dir <= 0) { tsHas = false; tsCur = std::min<long> ((long) sm.pcm.size() - 1, tsPosAt (x)); tsZoomOn = true; return true; }                 // overview (Point): the cursor goes there
        if (dir <= 0 && ((inX && y >= G.pb0 && y < G.pb1) || (x >= 46 && x < 592 && y >= 113 && y < 118))) { tsPlH = true; plStart (14, x, y); return true; }                      // play bars: red above the strip, green above the detail
        if (dir > 0 && inX && y >= G.st0 && y < G.st1) { tsAnc = tsDa = tsDb = tsPosAt (x); tsDrag = true; return true; }                                                          // right button in the strip: mark an area
        if (dir <= 0 && inX && y >= G.st0 && y < G.st1) { tsHas = false; tsCur = std::min<long> ((long) sm.pcm.size() - 1, tsPosAt (x)); tsZoomOn = true; return true; }             // left click in the strip: cursor + detail (as before on this screen)
        if (dir <= 0 && x >= 10 && x < 25 && y >= G.lb0 && y < G.lb1) { tsPlH = false; plStart (14, x, y); return true; }                                                           // left box beside the strip: From..To (like the Param page)
        if (dir <= 0 && x >= 10 && x < 25 && y >= 118 && y < 183) { if (tsHas || dOn) { tsPlH = false; plStart (14, x, y); } return true; }                                    // left box beside the detail: green, 4 stages
        if (dir <= 0 && dOn && x >= 48 && x < 590 && y >= 119 && y < 182) { tsTime = std::max (0L, std::min ((long) sm.pcm.size() - 1, w0 + (long) ((x - 48) / 2) * wst)); return true; }   // left click in the detail: red line (Current Point)
    }
    if (tsLike() && overlay == Overlay::None && ! tsSearch && tsSt == 0 && loopSample() >= 0 && ! mem().samples[(size_t) loopSample()].pcm.empty())      // user 11.12. 16:51: the graphs behave like the Loop & Smoothing page (Sample menu variant), zones as there
    {
        const auto& sm = mem().samples[(size_t) loopSample()]; long w0 = 0, wst = 1; const bool dOn = tsDetWin (w0, wst);
        const bool inX = x >= 30 && x < 495;
        { int sd = 0; if (scrollAt (x, y, sd)) { scrollDown (sd, dir); return true; } }                // move boxes left / right of the detail: left button = left, right button = right, held = repeat (Loop page)
        { const int w = tsPointAt (x, y); if (w >= 0) { tsPointClick (w, dir); return true; } }        // From / To label: as on the enlarged view (manual p.4-7, Rule 4)
        const WaveGeo g = wg();
        if (inX && y >= g.ov0 && y < g.ov1 && dir <= 0) { tsHas = false; tsCur = std::min<long> ((long) sm.pcm.size() - 1, tsPosAt (x)); tsZoomOn = true; return true; }                // overview (Point): the cursor goes there
        if (dir <= 0 && ((inX && y >= g.pb0 && y < g.pb1) || (x >= 46 && x < 475 && y >= 154 && y < 158))) { tsPlH = true; plStart (14, x, y); return true; }                    // play bars above the strip / above the detail: left = scrub (red/green), speed + direction by x
        if (dir > 0 && inX && y >= g.st0 && y < g.st1) { tsAnc = tsDa = tsDb = tsPosAt (x); tsDrag = true; return true; }                                                         // right button in the strip: mark an area
        if (dir <= 0 && dOn && x >= 46 && x < 475 && y >= 158 && y < 191) { tsTime = std::max (0L, std::min ((long) sm.pcm.size() - 1, w0 + (long) ((x - 48) / 2) * wst)); return true; }   // left click in the detail: red line (Current Point)
    }
    if (tsLike() && overlay == Overlay::None && ! tsSearch && dir <= 0 && loopSample() >= 0 && x >= 10 && x < 26 && y >= wg().lb0 && y < wg().lb1) { tsPlH = false; plStart (14, x, y); return true; }
    if (tsLike() && overlay == Overlay::None && ! tsSearch && tsSt == 0 && dir <= 0 && loopSample() >= 0 && x >= 10 && x < 26 && y >= 158 && y < 191) { long w0 = 0, wst = 1; if (tsHas || tsDetWin (w0, wst)) { tsPlH = false; plStart (14, x, y); } return true; }      // left box beside the detail = green: plays the marked area / the shown detail, 4 stages by height (Loop page zone 8, user 12.12.)       // play From..To (captures 15:35)
    if (tsLike() && overlay == Overlay::None && ! tsSearch && dir <= 0 && loopSample() >= 0 && x >= 32 * kCellW && x < 39 * kCellW && y >= 16 * kCellH && y < 17 * kCellH) { opNorm = ! opNorm; return true; }
    if (tsLike() && ! tsSearch && tsLAt (x, y)) { tsMoveL = tsMoveL ? 0 : 1; return true; }             // L: On <-> Off (Param page, Rule 4)       // Fast / Norm1 (captures 15:30 -> 15:35: the label changes)
    if (tsLike() && overlay == Overlay::None && dir <= 0 && loopSample() >= 0 && (tsSearch || pageId == "TimeStretch" || (x >= 506 && x < 630 && y >= 173 && y < 187)))
    {
        const int k = keyAt (x, y);
        if (tsSearch)
        {
            if (k == 4) { tsSearch = false; return true; }
            if (x >= 32 * kCellW && x < 39 * kCellW && y >= 23 * kCellH && y < 24 * kCellH) { opNorm = ! opNorm; return true; }
            if (tsLAt (x, y)) { tsMoveL = tsMoveL ? 0 : 1; return true; }                                                   // L: On <-> Off by a click (user 12.12. 13:34; function of L not known yet, like the Loop page)      // [Norm1] / [ Fast] switches here as well (user 12.12., capture 13:29; like the Loop W.Graph)
            const auto& sm = mem().samples[(size_t) loopSample()];
            (void) sm;
        }
        else if (k == 0 && ! tsAuto) { tsSearch = true; if (tsCur < 0) tsCur = 8175; return true; }
        else if (x >= 506 && x < 630 && y >= 173 && y < 187) { tsSearch = true; if (tsCur < 0 && ! tsHas) tsCur = 8175; return true; }      // W.Graph: enlarged view (capture 12.12. 13:14, like the Loop page), Param goes back                                                                  // Search -> Search screen, Param -> back
        else if (k == 4)                                                                                                    // Exec
        {
            const auto& sm = mem().samples[(size_t) loopSample()]; const long len = (wT() >= 0 ? wT() : sm.susE) - wF();
            if (tsRatio == 100) { dlgHead = "Can't Execute."; dlgHeadCol = 13; tsMsg = "   Ratio = 100%"; svSt = SvSt::CantExec; }                                       // OS message table 0xc0b55
            else if (len <= 0) { dlgHead = "Can't Execute."; dlgHeadCol = 13; tsMsg = "   From-To = 0"; svSt = SvSt::CantExec; }
            else { tsSt = 1; tsMs = 0; tsZoomOn = false; }
            return true;
        }
    }
    if (pageId == "TimeStretch" && tsSt == 1) return true;                                                                  // running: no input
    if (opSt != 0) return true;
    if (pageId == "DigitalFilter" && dfSt != 0) return true;
    if (pageId == "DigitalFilter" && overlay == Overlay::None && dir <= 0 && loopSample() >= 0 && keyAt (x, y) == 4) { dfStart(); dfSt = 1; dfMs = 0; return true; }
    { int r = 0, c0 = 0, nn = 0; long st = 1; if (dir != 0 && tsGroup (x, y, r, c0, nn, st)) { tsStep (r, dir < 0 ? -1 : 1, st); return true; } }
    if (dir <= 0 && ceHit (x, y)) { ceDrag = ceHit (x, y); ceDragTo (x, y); return true; }
    if (dir <= 0 && opBoxAt (x, y))                                                                    // Play: the whole sample while the button is held (status "Play/---", capture 13:52)
    {
        const int q = loopSample(); const auto& m = mem().samples[(size_t) q]; const long n = std::max (1L, (long) m.pcm.size());
        plSmp = q; plGrp = -1; plInBar = false; plZone = 15; plMode = 1; plWrap = false; plA = std::max (0L, std::min (n - 1, m.startW)); plB = n - 1; plUpdate (x, y); plPos = (double) plA; ++plId; plSend (true); return true;
    }
    if (! keyOnList().empty() && overlay == Overlay::None && ! selSample && ! ascii && keyAt (x, y) == 1 && loopSample() >= 0
        && (int) shownKeys.size() > 1 && shownKeys[1].rfind ("\001Key", 0) == 0)                                                // F2 Key On Mode: left next, right previous (GUESS)
    {
        const int n = (int) keyOnList().size();
        pkIdx = (pkIdx + (dir > 0 ? n - 1 : 1)) % n; keyOnApply(); return true;
    }
    { int r = 0, c0 = 0, nn = 0; long st = 1; if (dir != 0 && trGroup (x, y, r, c0, nn, st)) { trStep (r, dir < 0 ? -1 : 1, st); return true; } }
    if (pageId == "CutSplice" && overlay == Overlay::None && dir <= 0 && loopSample() >= 0)
    {
        const int k = keyAt (x, y);
        if (k == 4) { const auto& sm = mem().samples[(size_t) loopSample()]; if ((csTo >= 0 ? csTo : sm.susE) - csFrom <= 0) opCant ("   From-To = 0"); else opStart (3); return true; }
        else if (k == 1) { csKey = (csKey + 1) % 6; return true; }
        else if (x >= 32 * kCellW && x < 39 * kCellW && y >= 16 * kCellH && y < 17 * kCellH) { opNorm = ! opNorm; return true; }
    }
    if ((pageId == "Truncate" || pageId == "AreaErase") && overlay == Overlay::None && dir <= 0 && loopSample() >= 0)                                      // strip click = cursor + detail (photo e2f74a95); overview click = Search (way GUESSED)
    {
        const int k = keyAt (x, y);
        if (k == 4) { const auto& sm = mem().samples[(size_t) loopSample()]; if ((trTo >= 0 ? trTo : sm.susE) - trFrom <= 0) opCant ("   From-To = 0"); else opStart (pageId == "AreaErase" ? 2 : 1); return true; }   // (the graphs work like Time Stretch now, Rule 5)
    }
    if (inWaveLike() && ! tsSearch && overlay == Overlay::None && dir <= 0 && loopSample() >= 0 && ! selSample && ! ascii && x >= 506 && x < 630 && y >= 173 && y < 187)
    { tsSearch = true; inTarget = 0; tsCur = -1; tsHas = false; tsTime = -1; tsZoomOn = false; return true; }      // W.Graph: enlarged view of the target source (captures 13.12. 11:40)
    if (inWaveLike() && ! tsSearch && overlay == Overlay::None && dir <= 0 && loopSample() >= 0 && ! selSample && ! ascii)                     // Source1 / Source2 graphs: play bar = whole sample, left box = From..To (Rule 5, like Time Stretch)
    { int g = 0; const int z = inZone (x, y, g); if (z == 1 || z == 3) { inPlay (g, z == 1, x, y); return true; } }
    if (pageId == "RateConvert" && overlay == Overlay::None && dir <= 0 && loopSample() >= 0 && keyAt (x, y) == 0 && ! selSample && ! ascii) { rcCorrect(); return true; }   // F1 Correct (manual Adv. 3-55)
    if (overlay == Overlay::None && dir <= 0 && loopSample() >= 0 && keyAt (x, y) == 4 && ! bcSearch && ! selSample && ! ascii)                                           // Exec of the other Sample pages (generic run)
    {
        if (pageId == "RateConvert") { opStart (4); return true; }
        if (pageId == "BitConvert") { opStart (5); return true; }
        if (pageId == "CompExpand") { opStart (6); return true; }
        if (pageId == "Insert" || pageId == "Mixing" || pageId == "Combine") { opStart (7); return true; }
    }
    if (dir != 0 && (pageId == "Insert" || pageId == "Mixing" || pageId == "Combine") && ! tsSearch && overlay == Overlay::None && loopSample() >= 0 && ! selSample && ! ascii)
    {
        int id = 0, r = 0, c0 = 0, nn = 0; long st = 1;
        if (inGroup (x, y, id, r, c0, nn, st)) { inStep (id, dir < 0 ? -1 : 1, st); return true; }                       // digit pair: left Dec, right Inc (like Truncate)
        const int row = y / kCellH, col = x / kCellW; const int n = (int) mem().samples.size();
        if (row == 4 && col >= 9 && col < 30)                                                                             // Destin name: left Dec, right Inc through the filled slots (Rule 4, like the sources)
        {
            int cur = loopSample();
            for (int k = 1; k <= n; ++k) { const int c = ((cur + (dir < 0 ? -k : k)) % n + n) % n; if (slotFilled (c)) { cur = c; break; } }
            smpTarget = cur; return true;
        }
        if ((row == 6 || row == 10) && col >= 9 && col < 33)                                                              // source name: left Dec, right Inc (filled slots)
        {
            int cur = row == 6 ? inSlot1() : inSlot2();
            for (int k = 1; k <= n; ++k) { const int c = ((cur + (dir < 0 ? -k : k)) % n + n) % n; if (slotFilled (c)) { cur = c; break; } }
            if (row == 6) inS1 = cur; else inS2 = cur;
            inF1 = 0; inT1 = -1; inF2 = 0; inT2 = -1; return true;
        }
    }
    if (dir != 0 && bcField (x, y)) { bcStep (bcField (x, y), dir < 0 ? -1 : 1); return true; }
    if (pageId == "BitConvert" && overlay == Overlay::None && dir <= 0 && loopSample() >= 0)                                  // Param <-> Search (the way into the Search screen is GUESSED: click on the overview / strip)
    {
        const int k = keyAt (x, y);
        (void) k;                                                                                     // the graphs work like Time Stretch now (Rule 5); W.Graph opens the enlarged view
    }
    if (dir != 0 && rcField (x, y)) { rcStep (rcField (x, y), dir < 0 ? -1 : 1); return true; }
    if (dir != 0 && ceField (x, y)) { ceStep (ceField (x, y), dir < 0 ? -1 : 1); return true; }
    if (dir != 0 && dfField (x, y)) { dfStep (dfField (x, y), dir < 0 ? -1 : 1); return true; }
    if (dir != 0 && tsYAt (x, y)) { tsYStep (dir < 0 ? -1 : 1); return true; }
    if (dir != 0 && tsXAt (x, y)) { tsXStep (dir < 0 ? -1 : 1); return true; }
    if (dir != 0 && wgFieldAt (x, y)) { wgStep (wgFieldAt (x, y), dir < 0 ? -1 : 1, 1); return true; }
    if (dir != 0 && tsField (x, y)) { tsFieldStep (tsField (x, y), dir < 0 ? -1 : 1); return true; }       // From / To: left Dec, right Inc
    if (pageId == "AutoTrunNorm" && overlay == Overlay::None && dir <= 0)                                    // mark samples (check mark); AllOn = all / none
    {
        { int c0 = 0, nn = 0; long st = 1; if (dir != 0 && atnNumGroup (x, y, c0, nn, st)) { atnTop = std::max (0, std::min (512 - 16, atnTop + (dir < 0 ? -1 : 1) * (int) st)); return true; } }       // number: left Dec, right Inc (list start; GUESS)
        const int r = y / kCellH - 7;
        if (dir != 0 && (atnOnMode (x, y) || atnOnFade (x, y))) { atnStep (dir, atnOnFade (x, y)); return true; }       // left Dec, right Inc
        if (r >= 0 && r < 16 && atnOnRow (x, y)) { atnMarks.flip ((size_t) (atnTop + r)); return true; }
        if (keyAt (x, y) == 4) { if (atnSt != 1) { atnRun(); atnSt = 1; atnMs = 0; } return true; }                         // Exec: the marked samples are truncated / normalized at once, then the message sequence of the photo
        if (atnSt == 1) return true;
        if (keyAt (x, y) == 0) { atnAll = ! atnAll; atnMarks.reset(); if (atnAll) for (int k = 0; k < 512; ++k) if (slotFilled (k)) atnMarks.set ((size_t) k); return true; }       // F1 AllOn / AllOff like Copy MIDI/EQ and Listen Delete (label flips only with F1)
    }
    if (selPatch) return patchClick (x, y, dir);
    if (sysDump) return true;
    if (svBusy()) return svClick (x, y, dir);
    if (symClick (x, y, dir)) return true;
    if (onSampSym (x, y) && dir > 0 && pageId == "Sampling") { if (sampName.empty()) sampName = "NEW:Unnamed"; openNameEdit(); return true; }                    // right button: Name (ASCII keyboard)
    if (onSampSym (x, y) && dir > 0 && loopSample() >= 0) { const int q = loopSample(); patNameIdx = 30000 + q; std::string n = mem().samples[(size_t) q].name; while (! n.empty() && n.back() == ' ') n.pop_back(); asciiBuf = n; asciiOw = true; asciiCur = std::min (15, (int) n.size()); ascii = true; return true; }   // right button: Name (manual OP-760-1 p.4-4)
    if (onSampSym (x, y) && dir <= 0) { smpFor = -1; selSample = true; selTop = 0; selCur = -1; return true; }                    // sample symbol: Select Sample list (like the New key)
    if (onPerfSym (x, y) && dir > 0) { const int pi = std::max (0, std::min ((int) mem().perfNames.size() - 1, curPerf)); patNameIdx = 10000 + pi; std::string n = mem().perfNames[(size_t) pi]; while (! n.empty() && n.back() == ' ') n.pop_back(); asciiBuf = n; asciiOw = true; asciiCur = std::min (15, (int) n.size()); ascii = true; return true; }   // right button: Name
    if (onPerfSym (x, y) && dir <= 0) { patPart = -2; selPatch = true; patTop = 0; patCur = -1; patSort = 0; return true; }       // document symbol of the performance: Select Performance (photo 09.12.)
    if (onPartSym (x, y) >= 0 && dir <= 0) { patPart = onPartSym (x, y); patSort = 0; selPatch = true; patTop = 0; patCur = -1; return true; }   // left button: Select Patch list
    if (onPartSym (x, y) >= 0 && dir > 0)                                                                                      // right button: Name (ASCII keyboard on the patch name)
    {
        const int pi = patchCount() > 0 ? part[onPartSym (x, y)].patch : -1;
        if (pi >= 0 && pi < patchCount()) { patNameIdx = pi; std::string n = mem().patchNames[(size_t) pi]; while (! n.empty() && n.back() == ' ') n.pop_back(); asciiBuf = n; asciiOw = true; asciiCur = std::min (15, (int) n.size()); ascii = true; }
        return true;
    }
    if (onOrigKey (x, y) && dir != 0) { stepOrigKey (dir); return true; }                                  // Orig Key: left Dec, right Inc
    if (onSampName (x, y) && dir != 0) { int c0 = 0, nn = 0; long st = 1; smpNumGroup (x, y, c0, nn, st); stepSmpTarget (dir < 0 ? -1 : 1, st); return true; }                              // name line: left Dec, right Inc
    if (onPerfNumber (x, y) && dir != 0) { selectPerf (curPerf + (dir < 0 ? -1 : 1)); return true; }
    if (onPartialName (x, y) && dir != 0) { stepPartial (dir < 0 ? -1 : 1); return true; }
    if (dir != 0 && sliderAt (x, y) >= 0) { sliderDrag = sliderAt (x, y); envDragTo (x, y); return true; }
    if (dir < 0 && envHit (x, y) >= 0) { envDrag = envHit (x, y); return true; }                  // left button on a point: drag it
    if (dir != 0 && pageId != "SysVolID" && envFieldAt (x, y) >= 0) { editEnv (envFieldAt (x, y), dir < 0 ? -1 : 1); return true; }
    if (pageId == "LoopSmooth" && ! sampName.empty() && overlay == Overlay::None && dir <= 0 && y >= 4 * kCellH && y < 5 * kCellH && x >= 6 * kCellW && x < 22 * kCellW)
    { ascii = true; asciiBuf = sampName; asciiOw = true; asciiCur = std::min (15, (int) asciiBuf.size()); return true; }          // click on the name: rename
    if (pageId == "PatchSplit" && overlay == Overlay::None && dir <= 0 && keyAt (x, y) >= 0 && patchHave())
    {
        const int k = keyAt (x, y);
        splitSync();
        if (k == 0) splMidi = (splMidi + 1) % 3;
        else if (k == 1) splMode = (splMode + 1) % 3;
        else if (k == 2) { if (splMode == 0) splitSet (curNote, curNote); else splitSet (splLo, splHi); }
        return true;
    }
    if (pageId == "PartialQS" && overlay == Overlay::None && dir <= 0 && keyAt (x, y) == 0)
    { quickSamp = true; quickBack = pageId; setPage ("Sampling"); quickSamp = true; sampSt = SampSt::Idle; return true; }               // F1 Smpling: the quick Sampling display
    if (pageId == "Sampling" && overlay == Overlay::None && sampSt == SampSt::Done && dir != 0 && x >= 506 && x < 630 && y >= 37 && y < 51)      // click on the Loop Mode box: FWD / 1Shot
    {
        smpLoopOneShot = ! smpLoopOneShot;
        auto& v = mem();
        for (int i = lastStore.slot0; i < lastStore.slot0 + lastStore.nSlots && i < (int) v.samples.size(); ++i) v.samples[(size_t) i].loopMode = smpLoopOneShot ? 2 : 0;
        if (onSound) onSound (std::make_shared<const DiskVolume> (v));
        return true;
    }
    if (pageId == "Sampling" && overlay == Overlay::None && sampSt == SampSt::Working && keyAt (x, y) < 0 && dir != 0)           // mouse buttons: left Mark, right Stop (Wait Trigger: right Cancel)
    {
        if (rec->state() == Recorder::Rec) { if (dir < 0) rec->mark(); else rec->stop(); }
        else if (dir > 0) { rec->cancel(); sampSt = SampSt::Idle; }
        return true;
    }
    if (pageId == "Sampling" && overlay == Overlay::None && dir <= 0 && keyAt (x, y) >= 0)
    {
        const int k = keyAt (x, y);
        smpMsg.clear();
        if (sampSt == SampSt::Idle)
        {
            if (k == 0) { selSample = true; selTop = 0; selCur = -1; return true; }                                              // New: Select Sample dialog
            if (k == 1) { smpMon = ! smpMon; return true; }                                                                      // MonOn / MonOff
            if (k == 2)                                                                                                          // Ready
            {
                if (sampName.empty()) { svSt = SvSt::NameAsk; return true; }                                                     // "Please set name. How about this name ?"
                if (smpArm()) sampSt = SampSt::Armed;
                return true;
            }
            if (k == 4 && quickSamp) { const std::string b = quickBack; quickSamp = false; go (b); return true; }       // Exit (Quick Sampling: back to its page)
        }
        else if (sampSt == SampSt::Armed)
        {
            if (k == 0) { rec->start(); sampSt = SampSt::Working; return true; }                                                 // Start
            if (k == 1) { smpMon = ! smpMon; return true; }
            if (k == 2) { rec->cancel(); sampSt = SampSt::Idle; return true; }                                                   // Cancel
        }
        else if (sampSt == SampSt::Working)
        {
            if (k == 2 && rec->state() != Recorder::Rec) { rec->cancel(); sampSt = SampSt::Idle; return true; }                // Cancel (while it waits for the trigger)
        }
        else if (sampSt == SampSt::Done)
        {
            if (k == 0 && smpMarks > 0) { smpPointSel = (smpPointSel + 1) % (smpMarks == 1 ? 3 : 4); smpApplyPoint(); return true; }   // Point: Start-End, Start-Mark, Mark-End ...
            if (k == 1) { smpUndo(); sampSt = smpArm() ? SampSt::Armed : SampSt::Idle; return true; }                            // Retry: the take is discarded
            if (k == 2)                                                                                                          // Next: ready for the next sample
            {
                sampSt = SampSt::Idle; sampName.clear(); smpTarget = -1;
                if (quickSamp) { const std::string b = quickBack; quickSamp = false; setPage (b); if (lastStore.partialAt >= 0) curPartial = lastStore.partialAt; }
                return true;
            }
            if (k == 3) { sampSt = SampSt::Idle; fromSampling = true; go ("LoopSmooth"); return true; }                          // Loop
            if (k == 4)                                                                                                          // End: back to the Sampling page with this sample
            {
                auto& v = mem();
                if (lastStore.valid && lastStore.slot0 < (int) v.samples.size()) sampName = v.samples[(size_t) lastStore.slot0].name;
                sampSt = SampSt::Idle; smpTarget = lastStore.valid && slotFilled (lastStore.slot0) ? lastStore.slot0 : -1;         // the recorded sample stays selected (user 17.12. 16:42)
                if (quickSamp) { const std::string b = quickBack; quickSamp = false; setPage (b); if (lastStore.partialAt >= 0) curPartial = lastStore.partialAt; }
                return true;
            }
        }
        return true;
    }
    if (overlay == Overlay::PartMap)                                    // Part Map: display only; a click outside closes
    {
        int rx, ry, rw, rh; menuRect (rx, ry, rw, rh);
        const int i = itemAt (x, y);
        if (i >= 0) editPart (i, 1, dir > 0 ? 1 : -1);                                             // program number of the part: left = Dec, right = Inc (photo: Dec/Inc); below the first = Off
        else if (x < rx || x >= rx + rw || y < ry || y >= ry + rh) { overlay = Overlay::None; hoverIdx = -1; }
        return true;
    }
    if (overlay == Overlay::SoloMute)                                   // Sol/Mut: S / M of a part, All up of a column; a click outside closes
    {
        int rx, ry, rw, rh; menuRect (rx, ry, rw, rh);
        const int i = itemAt (x, y);
        if (i >= 0) { if (dir <= 0) smSet (i, 0); }                                                // left button = Select (photo: Select/-), right does nothing
        else if (x < rx || x >= rx + rw || y < ry || y >= ry + rh) { overlay = Overlay::None; hoverIdx = -1; }
        return true;
    }
    if (overlay == Overlay::FileInfo)
    {
        int rx, ry, rw, rh; menuRect (rx, ry, rw, rh);
        if (onInfoArrows (x, y))                                         // left button = down, right button = up
        {
            int a, b, c; const int tot = (int) infoLines (infoFile, a, b, c).size();
            infoTop = std::max (0, std::min (std::max (0, tot - 5), infoTop + (dir > 0 ? -1 : 1)));
        }
        else if (x < rx || x >= rx + rw || y < ry || y >= ry + rh) { overlay = Overlay::None; hoverIdx = -1; }
        return true;
    }
    if (overlay == Overlay::Init)                                       // Initialize list: mark rows, TG, AllOn/Off, Initial, VolInfo; a click outside closes (GUESS 12.12.)
    {
        if (initVolInfo) { initVolInfo = false; return true; }
        if (initAsk)                                                    // Delete: "Are you sure?" Yes (F1) / No (F3) (manual Adv. 5-3; layout GUESS like the Confirmation dialogs)
        {
            if (dir > 0) { initAsk = false; return true; }
            if (x >= 202 && x < 294 && y >= 125 && y < 139) { initAsk = false; deleteExec(); }
            else if (x >= 314 && x < 390 && y >= 125 && y < 139) initAsk = false;
            return true;
        }
        int rx, ry, rw, rh; menuRect (rx, ry, rw, rh);
        const int i = itemAt (x, y);
        if (i == 110) { initTg = (initTg + (dir > 0 ? 1 : 7)) % 8; initTop = 0; initCur = 0; initMarks.reset(); return true; }      // GUESS 12.12.: left = Dec, right = Inc through the targets
        if (i == 100) { bool any = false; for (int k = 0; k < initCount(); ++k) any |= initMarks[(size_t) k]; initMarks.reset(); if (! any) for (int k = 0; k < initCount(); ++k) if (initRow (k).named) initMarks.set ((size_t) k); return true; }
        if (i == 101) { if (initCmd == 1) copyExec(); else if (initCmd == 2) { bool any = false; for (int k = 0; k < initCount(); ++k) any |= initMarks[(size_t) k]; if (any || initRow (initCur).named) initAsk = true; } else initExec(); return true; }
        if (i == 102) { initVolInfo = true; return true; }
        if (i >= 0 && i < 13) { const int k = initTop + i; initCur = k; if (dir <= 0 && initRow (k).named) initMarks.flip ((size_t) k); return true; }      // left = mark (commands cannot be executed on unnamed sounds)
        if (x < rx || x >= rx + rw || y < ry || y >= ry + rh) { overlay = Overlay::None; hoverIdx = -1; }
        return true;
    }
    if (overlay == Overlay::SelectTarget)
    {
        const int i = dir > 0 ? -1 : itemAt (x, y);
        if (i >= 0 && pageId == "DiskSave") { if (i != svTg) { svTg = i; svHdMark.clear(); svTop = 0; } }      // manual: the marks are cancelled when the target changes
        else if (i >= 0 && i != tgSel) { tgSel = i; diskMarks = 0; diskTop = 0; }     // manual Advanced p.3-71: marks are cancelled when changing the Target
        overlay = Overlay::None; hoverIdx = -1;
        return true;
    }
    if (overlay == Overlay::SelectVolId)
    {
        const int i = dir > 0 ? -1 : itemAt (x, y);
        if (i == 102 && dir <= 0)                                                // Make: ASCII keyboard for a new Volume ID (photo: opens on top of the list, "ID:" of the current ID in the field)
        {
            std::string id = idHot >= 0 && idHot < (int) volIds().size() ? volIds()[(size_t) idHot] : (pageId == "SysVolID" ? (sys.vid.empty() && memLoaded ? mem().id : sys.vid) : idSel);
            if (! id.empty() && id[0] >= '0' && id[0] <= '9') while (id.size() < 3) id = " " + id;                  // numbers right-aligned as in the list (photo: " 60:")
            ascii = true; asciiBuf = id + ":"; asciiBuf.resize (16, ' '); asciiOw = true; asciiCur = 0; patNameIdx = 9001; return true;
        }
        if (i == 110 || i == 100 || i == 102) return true;                    // arrows / Sort / Make: no function yet
        if (pageId == "SysVolID" && i == 101) return true;                      // manual: F2 is "---" when the list is opened from System Volume ID
        if (pageId == "SysVolID" && i >= 0 && i < (int) volIds().size()) sys.vid = volIds()[(size_t) i];
        else if (i == 101 && pageId == "DiskSave") { svId.clear(); svHdMark.clear(); }
        else if (i >= 0 && i < (int) volIds().size() && pageId == "DiskSave") { svId = volIds()[(size_t) i]; svHdMark.clear(); }
        else if (i == 101) { idSel.clear(); diskMarks = 0; }
        else if (i >= 0 && i < (int) volIds().size()) { idSel = volIds()[(size_t) i]; diskMarks = 0; }
        else if (i < 0 && dir <= 0) { int rx, ry, rw, rh; menuRect (rx, ry, rw, rh); if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) return true; }
        overlay = Overlay::None; hoverIdx = -1;
        return true;
    }
    if (overlay == Overlay::SelectDrive && brkAt (x, y) >= 0 && cdDiscAt (x, y) < 0) return true;      // "[-]" of a drive without a changer: nothing to change, the window stays open
    if (overlay == Overlay::SelectDrive && cdDiscAt (x, y) >= 0)                               // "[n]": status Dec/Inc (photo): left click previous disk, right click next (GUESS), the window stays open
    {
        const int n = (cdDiscAt (x, y) + (dir > 0 ? 1 : 5)) % 6;
        if (onCdDisc) onCdDisc (n);
        if (diskCd == onCd().id) { diskMarks = 0; diskTop = 0; }                                 // another disk: the marks of the old one go (user 14.12. 16:57)
        return true;
    }
    if (overlay == Overlay::SelectDrive)
    {
        const int i = dir > 0 ? -1 : itemAt (x, y);
        const auto av = availDrives();
        const bool img = i >= 0 && i < (int) av.size() && av[(size_t) i] == 9;
        if (i >= 0 && i < (int) av.size()) { if (diskCd != av[(size_t) i]) { diskMarks = 0; diskTop = 0; } diskCd = av[(size_t) i]; }     // the last chosen drive stays active; "IMG File" also opens the Finder
        if (i != 10) { overlay = Overlay::None; hoverIdx = -1; }
        if (img) { if (onOpenImage) onOpenImage(); else { imgMsg = "Not available here"; imgMsgErr = true; } }
        return true;
    }
    if (overlay == Overlay::Mark)                                       // Mark (photos 13:07 / 13:08): an entry -> "Overwrite ?" Yes = the current page goes there, No = back to the list
    {
        if (markAsk >= 0)
        {
            const int b = dir > 0 ? 0 : markButton (x, y);
            if (b == 1) { jumpList[(size_t) markAsk] = { markName(), pageId }; markAsk = -1; overlay = Overlay::None; hoverIdx = -1; }
            else if (b == 2 || dir > 0) markAsk = -1;                      // No / right button: back to the list (GUESS)
            return true;
        }
        const int i = dir > 0 ? -1 : itemAt (x, y);
        if (i >= 0) { markAsk = i; return true; }
        overlay = Overlay::None; hoverIdx = -1;                             // right button or a click outside closes
        return true;
    }
    if (overlay == Overlay::Cmd) return cmdClick (x, y, dir);
    if (overlay != Overlay::None)
    {
        const int i = dir > 0 ? -1 : itemAt (x, y);
        const auto ov = overlay; const int mt = menuTab;
        overlay = Overlay::None; menuTab = -1; hoverIdx = -1;        // right button or a click anywhere closes
        if (i >= 0 && ov == Overlay::TabMenu) lastItem[mt] = i;
        if (i >= 0) go (ov == Overlay::Jump ? jumpList[(size_t) i].second : menuOf (mt).items[(size_t) i].second);
        if (i >= 0 && ov == Overlay::TabMenu && mt == 2) { partFromPatch = false; partGlobal = false; }   // Partial menu = Partial mode: only Single (manual Adv. 3-24)
        return true;
    }
    if (dir > 0 && pageId == "DiskLoad" && diskRowAt (x, y) >= 0)      // right button on a file = Info
    {
        infoFile = diskRowAt (x, y); infoTop = 0; overlay = Overlay::FileInfo; menuTab = -1; hoverIdx = -1; menuCur = -1;
        return true;
    }
    if (onDisplayPart (x, y)) { stepDisplayPart (dir > 0 ? 1 : -1); return true; }
    if (ppBarAt (x, y) >= 0) { ppPage = ppBarAt (x, y) + 1; return true; }       // Supplemental p.12: a square of the bar selects Perform Play 1-6
    if (pageId == "PerfPlay1" && keyAt (x, y) != 0 && y >= 7 * kCellH && y < (7 + (kbdOn ? 8 : 16)) * kCellH && partsOn())
    {
        if (onPartNum (x, y)) { partTop = std::max (0, std::min (16 - (kbdOn ? 8 : 16), topPart() + (dir > 0 ? 1 : -1))); return true; }       // GUESS 11.12. (see wheel)
        const int p = y / kCellH - 7 + topPart(), f = partField (x);
        if (ppPage > 1 && f != 0 && f != 1) { const int g = ppField (x); if (g >= 0) ppEdit (p, g, dir > 0 ? 1 : -1); return true; }
        // mouse over a part only marks it; left = Dec, right = Inc on the field (the displayed part is chosen in the Display line)
        if (f >= 0) editPart (p, f, dir > 0 ? 1 : -1);
        return true;
    }
    if (pageId == "LoopSmooth" && overlay == Overlay::None)
    {
        const int k = keyAt (x, y);
        if (! qsLoop && lsWide && k != 1 && k != 2) return lsWideDown (x, y, dir, k);                           // enlarged view: F5 Param returns; F2 key on mode / F3 L.Lock as before
        if (! qsLoop && loopSample() >= 0 && x >= 506 && x < 630 && y >= 173 && y < 187) { lsWide = true; return true; }      // W.Graph: enlarged wave-graph view (user 09.12. 17:16)
        if (! qsLoop && k >= 0)                                                                                // Sample menu: F1 Stereo/Mono (n/a), F2 key on mode, F3 L.Lock, F4 Recover, F5 Exec
        {
            if (loopSample() < 0) return true;
            if (k == 0) lsStereoToggle();
            else if (k == 1) { qlKeyOn = (qlKeyOn + 1) % 5; mem().keyOnMode = qlKeyOn; if (onSound) onSound (std::make_shared<const DiskVolume> (mem())); }
            else if (k == 2) qlLock = ! qlLock;
            else if (k == 3) lsRecover();
            else if (k == 4) lsExec();
            return true;
        }
        if (! qsLoop) goto loopCommon;
        if (k == 4) { fromSampling = false; if (mem().keyOnMode != 0) { mem().keyOnMode = 0; if (onSound) onSound (std::make_shared<const DiskVolume> (mem())); } qlKeyOn = 0; setPage (qsFrom); return true; }                                 // Exit: back to Performance Q-Sampling
        if (k == 0) { qlTruncate(); return true; }                                                              // F1 Trun
        loopCommon:
        if (k == 1) { qlKeyOn = (qlKeyOn + 1) % 5; mem().keyOnMode = qlKeyOn; if (onSound) onSound (std::make_shared<const DiskVolume> (mem())); return true; }                                               // F2 key on mode
        if (k == 2) { qlLock = ! qlLock; return true; }                                                         // F3 L.Lock / L.Unlk
        { int sd = 0; if (! qsLoop && scrollAt (x, y, sd)) { scrollDown (sd, dir); return true; } }
        if (dir <= 0 && loopSample() >= 0 && ! qsLoop) { const int pz = qlZone (x, y); if (pz == 1 || pz == 3 || pz == 4 || pz == 8) { plStart (pz, x, y); return true; } }       // play: upper frame / left box beside the strip = red, detail bar / left box beside the detail = green (film 10.12.)
        if (dir > 0 && qlZone (x, y) == 2 && loopSample() >= 0) { const long w = std::max (1L, mem().samples[(size_t) loopSample()].words); qlAnc = qlDa = qlDb = qlPosAt (x, w); qlDrag = true; return true; }   // confirmed by the user 09.12. 17:13: the zoom window is active only after an area was marked          // right button in the strip: mark an area (photo)
        if (dir < 0 && qlZone (x, y) == 5) { qlHoverTime(); return true; }                                      // left click in the detail: red line (Current Point) at the mouse (user 10.12.)
        if (qlOver (x, y)) { if (dir < 0) { const int q = loopSample(); if (q >= 0) { const auto& sm = mem().samples[(size_t) q]; qlTime = std::max (0L, std::min (sm.words - 1, (long) std::lround ((double) (x - 32) * lsWpp (sm.words)))); } } else qlSetPoint (x); return true; }
        const int f = qlField (x, y);
                if (f >= 0) { int c0 = 0, nn = 0; long st = 1; qlGroup (f, x, c0, nn, st); qlEdit (f, dir < 0 ? -1 : 1, st); return true; }
        if (qsLoop) return true;                                                                                // (Sample menu: the rest - menu bar, buttons - is handled below)
    }
    if (pageId == "MidiFilter" && overlay == Overlay::None && keyAt (x, y) < 0) { const int f = mfFieldAt (x, y); if (f >= 0) { mfEdit (f, dir > 0 ? 1 : -1); return true; } }       // left = Dec, right = Inc
    if (pageId == "PerfEQ" && overlay == Overlay::None && keyAt (x, y) < 0) { const int f = eqFieldAt (x, y); if (f >= 0) { eqEdit (f, dir > 0 ? 1 : -1); return true; } }       // value: left = Dec, right = Inc
    if (pageId == "ChannelConv" && overlay == Overlay::None && keyAt (x, y) < 0) { const int f = cuFieldAt (x, y); if (f >= 0) { cuEdit (f, dir > 0 ? 1 : -1); return true; } }       // left = Dec, right = Inc
    if (pageId == "SysVolID" && overlay == Overlay::None && ! ascii)
    {
        const int f = envFieldAt (x, y), k = keyAt (x, y);
        if (f >= 260 && f <= 264) { sys.vidMark ^= 1 << (f - 260); sys.vidCur = f - 260; return true; }
        if (f == 266 && dir <= 0) { idHot = -1; overlay = Overlay::SelectVolId; menuTab = -1; hoverIdx = itemAt (x, y); menuCur = -1; return true; }
        if (f == 265 && dir <= 0 && memLoaded) { ascii = true; asciiBuf = mem().id + ":" + mem().name; asciiBuf.resize (16, ' '); asciiOw = true; asciiCur = 0; patNameIdx = 9000; /* photo: ID: kept, name blank, cursor on first cell */ return true; }
        if (k == 0 && dir <= 0) { sys.vidMark = sys.vidMark == 31 ? 0 : 31; return true; }
        if (k == 2 && dir <= 0) { sysVolIdExec(); return true; }
    }
    if (pageId == "SysMIDI" && overlay == Overlay::None && dir <= 0 && keyAt (x, y) >= 1 && keyAt (x, y) <= 3) { sysStartDump (keyAt (x, y) == 1 ? 3 : keyAt (x, y) == 2 ? 2 : 1); return true; }          // F2 SmpDump, F3 SysDump, F4 VolDump
    if (sysPageAt (x, y) >= 0) { if (dir != 0) setPage (dir < 0 ? "SysPRM" : "SysPRM2"); return true; }        // Page< n>: left = Prev, right = Next
    if (modMonPageAt (x, y)) { if (dir > 0) setPage ("MidiMonitor"); return true; }       // Page< 1> -> Next: MIDI Monitor
    if (pageId == "QuickLoad" && overlay == Overlay::None)
    {
        if (qlTargetAt (x, y)) { qlTarget = std::max (0, std::min (2, qlTarget + (dir > 0 ? 1 : -1))); return true; }
        const int r = qlRowAt (x, y), k = keyAt (x, y);
        if (r >= 0) { qlCur = r; if (dir < 0) qlMark[qlTarget] ^= 1u << r; else { qsRow = r; setPage ("QLoadSel"); } return true; }       // left = Mark, right = Sel (photo status "Mark/Sel")
        if (k >= 0 && dir < 0) { if (k == 0) qlTarget = (qlTarget + 1) % 3; else if (k == 2) qlLoad(); else if (k == 3) qlSort(); else if (k == 4) qlDelete(); return true; }
    }
    if (pageId == "QLoadSel" && overlay == Overlay::None)
    {
        const int r = qlRowAt (x, y), k = keyAt (x, y);
        const auto e = qsEntries();
        if (r >= 0 && dir < 0 && r < (int) e.size()) { qlList[qlTarget][(size_t) qsRow] = e[(size_t) r]; setPage ("QuickLoad"); return true; }       // Select: register and back
        if (k == 4 && dir < 0) { setPage ("QuickLoad"); return true; }                                                                              // F5 Cancel
    }
    if (pageId == "MidiMonitor" && overlay == Overlay::None && keyAt (x, y) < 0) { const int f = mmFieldAt (x, y); if (f >= 0) { mmEdit (f, dir > 0 ? 1 : -1); return true; } }
    if (pageId == "CopyMidiEQ" && overlay == Overlay::None && keyAt (x, y) < 0) { const int f = cmFieldAt (x, y); if (f >= 0) { if (f < 2 && dir > 0) return true; cmEdit (f, dir > 0 ? 1 : -1); return true; } }
    if (pageId == "DiskConvert" && overlay == Overlay::None && akaiOn()) { const int f = akaiFieldAt (x, y); if (f == 1 || f == 2 || f >= 100) return akaiClick (x, y, dir); }   // Convert LD[A]: right button = Inc / select
    if (dir > 0) return false;
    if (pageId == "CopyMidiEQ" && overlay == Overlay::None) { const int k = keyAt (x, y); if (k == 0) { cmAll = ! cmAll; cmMark[0] = cmMark[1] = cmAll; cmDone = false; return true; } if (k == 2) { cmDone = cmMark[0] || cmMark[1]; if (cmDone) cmCopy(); return true; } }       // F1 AllOn / AllOff, F3 Copy
    if (pageId == "MidiMonitor" && overlay == Overlay::None) { const int k = keyAt (x, y); if (k == 0) { mmWait = true; mmRun = false; return true; } if (k == 2) { mmClear(); return true; } }       // F1 W.Trig, F3 Clear
    if (pageId == "ChannelConv" && overlay == Overlay::None) { const int k = keyAt (x, y); if (k == 1) { cuSort(); return true; } if (k == 2) { cuExec(); return true; } }       // F2 Ch Sort, F3 Exec
    if (isPartPage() && overlay == Overlay::None && ! selSample && ! ascii && dir <= 0 && keyAt (x, y) == 0)        // F1 Edit Mode: Global only when the Partial pages were opened from Perform / Patch (manual Adv. 3-24)
    { if (partFromPatch || partGlobal) partGlobal = ! partGlobal; return true; }
    if (pageId == "PartialSMT" && overlay == Overlay::None && ! selSample && ! ascii && dir <= 0 && keyAt (x, y) == 1) { smtStereo = ! smtStereo; return true; }     // F2 Mono / Stereo (OP-760-1)
    { int comp = 0; if (pageId == "PartialSMT" && overlay == Overlay::None && ! selSample && ! ascii && smtStereoAt (x, y, comp)) { smtStereoStep (comp, dir > 0 ? 1 : -1); return true; } }   // "*[1]" / "*[3]": stereo sample   // F1 Edit Mode Single / Global (manual Adv. p.3-24)
    if (pageId == "SysLDSV" && overlay == Overlay::None && dir <= 0)                                                  // F1 LoadPRM / F3 SavePRM (manual Adv. p.3-85)
    {
        const int k = keyAt (x, y);
        if (k == 0) { const Ui def; sys = def.sys; sysFromText (sysBackup); ldsvMsg = "Complete"; ldsvMs = 0; return true; }      // never saved: the defaults
        if (k == 2) { sysBackup = sysText(); if (onSysSave) onSysSave (sysBackup); ldsvMsg = "Complete"; ldsvMs = 0; return true; }
    }
    if (pageId == "ListenDelete" && overlay == Overlay::None)
    {
        const int k = keyAt (x, y), it = dlAt (x, y);
        if (it >= 0) { bool& b = it < 32 ? dlIgn[it] : dlCh[it - 32]; b = ! b; return true; }                 // left button: Mark
        if (dlSt == 1) { if (k == 2) { dlRun = false; dlSt = 2; return true; } return false; }                      // F3 Stop
        if (dlSt == 2)                                                                                                // F1 GoOn / F2 Cancel / F3 Exec
        {
            if (k == 0) { dlRun = true; dlSt = 1; dlBlink = true; dlMs = 0; return true; }
            if (k == 1) { dlSt = 0; dlLog.clear(); dlInfo = -1; return true; }
            if (k == 2) { dlSt = 3; return true; }
            return false;
        }
        if (dlSt == 3)                                                                                                // Target Patch: F1 All / F2 Sounded / F3 Cancel
        {
            if (k == 0 || k == 1) { dlTarget = k; dlSt = 4; return true; }
            if (k == 2) { dlSt = 2; return true; }
            return false;
        }
        if (dlSt == 4) { if (k == 0 || k == 2) { dlExec (k == 0); dlSt = 5; dlDoneMs = 0; return true; } return false; }   // Ver.2: Delete Partials and Samples ? Yes / No
        if (dlSt == 5) { dlSt = 0; return true; }
        if (k == 2) { dlRun = true; dlSt = 1; dlLog.assign (mem().patchKey.size(), std::array<bool, 88> {}); dlInfo = -1; dlBlink = true; dlMs = 0; return true; }   // F3 Start
        if (k == 0) { dlAll = ! dlAll; dlAllSet (dlAll); return true; }                                              // F1 AllOn / AllOff
    }
    if (pageId == "PerfEQ" && overlay == Overlay::None && keyAt (x, y) >= 0 && keyAt (x, y) < 2) { if (keyAt (x, y) == 0) eqStereo = ! eqStereo; else eqpBypass = ! eqpBypass; return true; }       // F1 Indivi / Stereo, F2 EQ On / Bypass
    if ((pageId == "PerfPlay1" || pageId == "DiskLoad" || pageId == "DiskSave" || (pageId == "ListenDelete" && dlSt == 0) || pageId == "ChannelConv" || pageId == "CopyMidiEQ" || pageId == "PerfEQ" || pageId == "MidiFilter" || pageId == "PerfUtility" || pageId == "DiskUtility" || pageId == "SysLDSV" || isSysPrm()) && keyAt (x, y) == 4 && overlay == Overlay::None) { overlay = Overlay::VolInfo; menuTab = -1; hoverIdx = -1; menuCur = -1; return true; }
    if (pageId == "PerfPlay1" && keyAt (x, y) == 2 && overlay == Overlay::None) { overlay = Overlay::SoloMute; menuTab = -1; hoverIdx = itemAt (x, y); menuCur = -1; return true; }       // F3 Sol/Mut
    if (pageId == "PerfPlay1" && keyAt (x, y) == 3 && overlay == Overlay::None) { overlay = Overlay::PartMap; menuTab = -1; hoverIdx = -1; menuCur = -1; return true; }       // F4 PartMap
    if (pageId == "PerfPlay1" && keyAt (x, y) == 0) { kbdOn = ! kbdOn; return true; }
    if (pageId == "PerfPlay1" && keyAt (x, y) == 1 && overlay == Overlay::None) { qsPart = std::max (0, std::min (31, selPart >= 0 ? selPart : 0)); setPage ("PerfQS"); return true; }      // F1 Q-Samp: Performance Quick Sampling
    if (pageId == "PartialQS" && overlay == Overlay::None && keyAt (x, y) == 3 && qsSample() >= 0)       // F4 Loop (photo: the key is there when the partial has a sample)
    { qlHas = false; qlZoomed = false; qlDrag = false; qlTime = -1; qsLoop = true; fromSampling = true; qsFrom = pageId; setPage ("LoopSmooth"); qsLoop = true; return true; }
    if (qsFieldAt (x, y) >= 0 && dir != 0)                                                        // L.P / U.P / Type: left Dec, right Inc
    {
        qsSync(); const int f = qsFieldAt (x, y), d = dir > 0 ? 1 : -1;
        if (f == 0) qsLo = std::max (21, std::min (qsHi, qsLo + d));
        else if (f == 1) qsHi = std::max (qsLo, std::min (108, qsHi + d));
        else qsType = std::max (0, std::min (17, qsType + d));
        return true;
    }
    if (isQs() && overlay == Overlay::None && keyAt (x, y) >= 0)
    {
        const int k = keyAt (x, y);
        if (k == 0) { quickSamp = true; quickBack = pageId; setPage ("Sampling"); quickSamp = true; sampSt = SampSt::Idle; return true; }     // F1 Smpling: the quick Sampling display
        if (k == 3 && qsSample() >= 0) { qlHas = false; qlZoomed = false; qlDrag = false; qlTime = -1; qsLoop = true; fromSampling = true; qsFrom = pageId; setPage ("LoopSmooth"); qsLoop = true; return true; }                     // F4 Loop: Sampling Loop of the sample
        if (k == 2) { qsMidi = ! qsMidi; return true; }                                                                                         // F3 MIDISel / MIDIOff
        if (k == 1 && dir <= 0 && pageId != "PartialQS") { qsMoveSet(); return true; }                                                                                   // F2 MoveSet (manual Adv. 3-10)
        if (k == 4 && pageId == "PerfQS") { setPage ("PerfPlay1"); return true; }                                                               // F5 Exit
        return true;
    }
    if (pageId == "LoadWave" && overlay == Overlay::None && wvClick (x, y, dir)) return true;
    if (pageId == "LoadImg")
    {
        const int k = keyAt (x, y);
        if (k == 0) { if (onOpenImage) onOpenImage(); else { imgMsg = "Not available here"; imgMsgErr = true; } return true; }
        if (k == 1)
        {
            if (! diskOk()) { imgMsg = "No disk image loaded"; imgMsgErr = true; }
            else if (onSaveImage) { std::string n = floppy.fileName; const auto dot = n.rfind ('.'); if (dot != std::string::npos) n.erase (dot); onSaveImage (n, floppy.bytes); }
            else { imgMsg = "Not available here"; imgMsgErr = true; }
            return true;
        }
        if (k == 2) { floppy = Floppy(); memLoaded = false; blankMem = false; diskImgs.clear(); saveMarks = 0; if (diskCd == 9) diskCd = -1; diskMarks = 0; imgMsg = "Floppy ejected"; imgMsgErr = false; return true; }
        if (k == 4) { go ("DiskLoad"); return true; }
    }
    if (pageId == "DiskSave" && overlay == Overlay::None && dir <= 0 && onDiskCd (x, y)) { overlay = Overlay::SelectDrive; menuTab = -1; hoverIdx = itemAt (x, y); menuCur = -1; return true; }
    if (pageId == "DiskSave" && overlay == Overlay::None && dir <= 0 && diskCd >= 0 && diskCd <= 6 && onCd && onCd().id == diskCd && keyAt (x, y) == 2)
    { dlgHead = "Can't Execute."; dlgHeadCol = 13; tsMsg = " CD-ROM Drive"; svSt = SvSt::CantExec; return true; }       // manual Adv. 3-73: no save to the CD-ROM drive
    if (pageId == "DiskSave" && overlay == Overlay::None && hdSaveMode())                          // hard disk image as current drive (18.12.)
    {
        if (dir <= 0 && y >= 5 * kCellH && y < 6 * kCellH && x >= 16 && x < 144) { overlay = Overlay::SelectTarget; menuTab = -1; hoverIdx = itemAt (x, y); menuCur = -1; return true; }
        if (dir <= 0 && y >= 5 * kCellH && y < 6 * kCellH && x >= 176 && x < 288) { idHot = -1; overlay = Overlay::SelectVolId; menuTab = -1; hoverIdx = itemAt (x, y); menuCur = -1; return true; }
        const auto list = svHdList(); const int n = (int) list.size();
        svHdMark.resize ((size_t) n, 0);
        if (dir <= 0 && x >= 6 * kCellW && x < 22 * kCellW && y >= 8 * kCellH && y < 24 * kCellH) { const int r = y / kCellH - 8 + svTop; if (r < n) svHdMark[(size_t) r] ^= 1; return true; }
        const int k = keyAt (x, y);
        if (dir <= 0 && k == 0) { bool all = n > 0; for (int i = 0; i < n; ++i) all = all && svHdMark[(size_t) i]; for (auto& m : svHdMark) m = all ? 0 : 1; return true; }
        if (dir <= 0 && k == 2)
        {
            bool any = false; for (char m : svHdMark) any = any || m;
            if (! any || n == 0) return true;
            const RolandHd* hd = rolandAt (diskCd);
            if (! hd) return true;
            if (! memVol.perfMaps.empty() && curPerf >= 0 && curPerf < (int) memVol.perfMaps.size())        // the parts as they are set on Perform Play
                for (int q = 0; q < 16; ++q) { auto& m = memVol.perfMaps[(size_t) curPerf]; m.patch[q] = part[q].patch; m.chan[q] = cuOff[q] ? 0 : part[q].ch; m.level[q] = part[q].lev; }
            RolandHd::SaveReq rq = svHdReq(); rq.sameName = -1;
            hd->save (mem(), rq, nullptr, svHdCnt);
            int same = 0; for (int i = 0; i < 5; ++i) same += svHdCnt.same[i];
            if (same > 0 && sys.overwrite == 0) { svLog.clear(); svHdName = svHdList()[0].first; for (int i = 0; i < n; ++i) if (svHdMark[(size_t) i]) { svHdName = svHdList()[(size_t) i].first; break; } svSt = SvSt::SameName; return true; }   // Overwrite Switch Off: "Same Name Found" (photo 18.12. 14:54)
            svHdRun (0);
            return true;
        }
        if (k == 0 || k == 2) return true;
    }
    if (pageId == "DiskSave" && overlay == Overlay::None && dir <= 0)
    {
        const int n = diskOk() ? (int) floppy.volumes.size() : 0;
        if (x >= 6 * kCellW && x < 22 * kCellW && y >= 8 * kCellH && y < 24 * kCellH) { const int r = y / kCellH - 8; if (r < n) saveMarks ^= 1u << r; return true; }
        if (keyAt (x, y) == 0) { const unsigned all = (1u << std::min (16, n)) - 1; saveMarks = saveMarks == all ? 0 : all; return true; }
        if (keyAt (x, y) == 2 && diskCd >= 0 && diskCd <= 7)                                       // no floppy as current drive (manual Adv. 3-73)
        { dlgHead = "Can't Execute."; dlgHeadCol = 13; tsMsg = diskCd == 7 ? " SCSI ID Error" : "Can't Communicate"; svSt = SvSt::CantExec; return true; }
        if (keyAt (x, y) == 2 && n > 0 && (saveMarks & ((1u << std::min (16, n)) - 1)) != 0) { svSt = SvSt::Scan; svMs = 0; svLog.clear(); svHd = false; return true; }
    }
    if ((pageId == "DiskSaveSys" || pageId == "DiskOptimize" || pageId == "DiskConvert") && overlay == Overlay::None && diskSysClick (x, y, dir)) return true;
    if ((pageId == "DiskLoad" || pageId == "DiskSave" || pageId == "LoadImg") && overlay == Overlay::None && dir <= 0 && keyAt (x, y) == 3 && ! ldDialog() && ! svDialog() && ldSt == LdSt::Idle)
    { sys.overwrite = sys.overwrite ? 0 : 1; return true; }                                       // F4 OW On / Off = the Overwrite Switch (System SCSI, manual Adv. 3-96)
    if (pageId == "DiskVolDump" && overlay == Overlay::None && dir <= 0)     // Volume Dump FD: F1 Save, F2 VolInfo, F3 Load, F4 Delete; rows: mark (OP-760-1)
    {
        const int r = vdRowAt (x, y), k = keyAt (x, y);
        if (r >= 0) { vdCur = r; vdMark ^= (uint8_t) (1u << r); return true; }
        std::vector<int> rows; for (int i = 0; i < 8; ++i) if ((vdMark >> i) & 1) rows.push_back (i); if (rows.empty()) rows.push_back (vdCur);
        if (k == 0) { if (! (memLoaded || floppy.ok)) { vdMsg = "No Data"; vdMs = 0; return true; } for (int i : rows) { vdSlot[(size_t) i] = mem(); vdUsed |= (uint8_t) (1u << i); } vdMark = 0; vdMsg = "Complete"; vdMs = 0; return true; }
        if (k == 1) { overlay = Overlay::VolInfo; menuTab = -1; hoverIdx = -1; return true; }
        if (k == 2)                                                                                   // Load: the dump replaces the internal memory (Supplemental: "lose the current sound data", Yes)
        {
            const int i = rows[0];
            if (! ((vdUsed >> i) & 1)) { vdMsg = "No Data"; vdMs = 0; return true; }
            memVol = vdSlot[(size_t) i]; memLoaded = true; perfX.clear(); curPartial = 0;
            if (! memVol.perfMaps.empty()) selectPerf (0);
            if (onSound) onSound (std::make_shared<const DiskVolume> (memVol));
            sendAllParts(); publishParts(); if (onMemStore) onMemStore();
            vdMark = 0; vdMsg = "Complete"; vdMs = 0; return true;
        }
        if (k == 3) { for (int i : rows) { vdSlot[(size_t) i] = DiskVolume(); vdUsed &= (uint8_t) ~(1u << i); } vdMark = 0; vdMsg = "Complete"; vdMs = 0; return true; }
    }
    if (pageId == "DiskUtility" && overlay == Overlay::None)                  // Utility: same drive / target / ID lines as Disk Load (photo)
    {
        if (dir <= 0 && keyAt (x, y) >= 0 && keyAt (x, y) <= 2)                // F1 ParkHds / F2 Restart / F3 Format (manual Adv. 3-84); images on the host: message only (GUESS wording, CantExec box)
        {
            const int k = keyAt (x, y);
            const bool hd = diskCd >= 0 && diskCd <= 6 && ! (onCd && onCd().id == diskCd);
            if (k == 0) { dlgHead = "Complete."; dlgHeadCol = 13; tsMsg = " Heads Parked"; }
            else if (k == 1) { dlgHead = "Complete."; dlgHeadCol = 13; tsMsg = " Restarted"; }
            else if (! hd) { dlgHead = "Can't Execute."; dlgHeadCol = 13; tsMsg = diskCd == 7 || diskCd >= 8 ? " Not SCSI Disk" : " CD-ROM Drive"; }     // manual: no command for CD-ROM / tape
            else { dlgHead = "Not Supported."; dlgHeadCol = 13; tsMsg = " Use Options"; }   // the image file is not erased from here (a blank image is made in Options)
            svSt = SvSt::CantExec; return true;
        }
        if (dir <= 0 && y >= 5 * kCellH && y < 6 * kCellH && x >= 16 && x < 144) { overlay = Overlay::SelectTarget; menuTab = -1; hoverIdx = itemAt (x, y); menuCur = -1; return true; }
        if (dir <= 0 && y >= 5 * kCellH && y < 6 * kCellH && x >= 176 && x < 288) { idHot = -1; overlay = Overlay::SelectVolId; menuTab = -1; hoverIdx = itemAt (x, y); menuCur = -1; return true; }
        if (onDiskCd (x, y)) { overlay = Overlay::SelectDrive; menuTab = -1; hoverIdx = itemAt (x, y); menuCur = -1; return true; }
    }
    if (pageId == "DiskLoad")
    {
        if (dir <= 0 && ldSt == LdSt::Idle && y >= 5 * kCellH && y < 6 * kCellH && x >= 16 && x < 144) { overlay = Overlay::SelectTarget; menuTab = -1; hoverIdx = itemAt (x, y); menuCur = -1; return true; }
        if (dir <= 0 && ldSt == LdSt::Idle && y >= 5 * kCellH && y < 6 * kCellH && x >= 176 && x < 288) { idHot = -1; overlay = Overlay::SelectVolId; menuTab = -1; hoverIdx = itemAt (x, y); menuCur = -1; return true; }
        if (onDiskCd (x, y)) { overlay = Overlay::SelectDrive; menuTab = -1; hoverIdx = itemAt (x, y); menuCur = -1; return true; }
        const int r = diskRowAt (x, y);
        if (r >= 0) { diskMarks.flip (r); return true; }
        if (keyAt (x, y) == 0) { const int n = diskCd < 0 ? 0 : (int) driveList()[(size_t) diskCd].files.size(); markAll (! diskMarks.all (n)); return true; }
        if (keyAt (x, y) == 2 && diskCd >= 0 && diskCd <= 6 && rolandAt (diskCd) && diskMarks != 0) { ldHd = diskCd; ldSt = LdSt::Confirm; return true; }   // Load from a Roland hard disk / CD
        if (keyAt (x, y) == 2 && diskCd == 9 && (! diskOk() || diskMarks == 0))
        { if (onOpenImage) onOpenImage(); else { imgMsg = "Not available here"; imgMsgErr = true; } return true; }       // IMG File without a mark: the Finder opens for the next image
        if (keyAt (x, y) == 2 && diskCd == 9 && diskOk() && diskMarks != 0) { ldHd = -1; ldSt = LdSt::Confirm; return true; }
    }
    if (onKeyboard (x, y))
    {
        const int n = noteAt (x, y);
        if (pageId == "PatchSplit" && dir > 0) { if (n >= 21) curNote = n; return true; }      // right button: Sel = this note becomes the Note# of the page
        if (isQs() && n >= 21) qsNote = n;                                  // Note# of the page
        if (n >= 0) { heldNote = n; heldCh = kbCh(); if (onNote) onNote (heldCh, n, true); return true; }
        return false;
    }
    const int t = tabAt (x, y);
    if (t >= 0)
    {
        overlay = Overlay::TabMenu; menuTab = t;
        menuCur = lastItem[t];
        hoverIdx = itemAt (x, y);
        return true;
    }
    if (fieldAt (x, y) == 2) { overlay = Overlay::Jump; menuTab = -1; hoverIdx = itemAt (x, y); menuCur = -1; return true; }
    if (fieldAt (x, y) == 1) { overlay = Overlay::Mark; menuTab = -1; markAsk = -1; hoverIdx = itemAt (x, y); menuCur = -1; return true; }       // Mark: register this page in the Jump list
    if (fieldAt (x, y) == 3 && comLive()) { overlay = Overlay::TabMenu; menuTab = 6; menuCur = -1; hoverIdx = itemAt (x, y); return true; }      // Com: Command menu (capture 12.12. 14:23)
    return false;
}

// ---------------------------------------------------------------------------------------------------- drawing
void Ui::drawFrame (Screen& s) const
{
    const PageDef* d = def();
    s.clear (Blue);
    const bool dim = titleDim();       // greyed (cyan) title buttons, e.g. while sampling (screenshots)
    // status line
    s.cellFill (0, 0, 30, 1, Green);
    { std::string vn = "Volume[-  :            ] ID:01";
      if (! splitDemo && partOk() && ! (mem().id.empty() && mem().name.empty())) { std::string n = mem().id + ":" + mem().name; n.resize (16, ' '); vn = "Volume[" + n + "] ID:01"; }
      s.text (0, 0, splitDemo ? "Volume[M.C:Micro-Comp 2] ID:01" : vn, Black); }
    s.cellFill (0, 30, 10, 1, White);
    s.text (0, 30, "\005", Black);
    if (statusButtons() == "--/MIDISel")        // proportional spacing measured from the photo (glyph origins in logical px)
    {
        static const int ox[10] = { 497, 513, 529, 543, 555, 569, 579, 593, 609, 625 };
        const std::string b = statusButtons();
        for (int i = 0; i < 10; ++i) { if (b[(size_t) i] == 'D') narrowD (s, ox[i], 0, Black); else s.textPx (ox[i], 0, std::string (1, b[(size_t) i]), Black, 16); }
    }
    else if (statusButtons().size() > 9) s.textPx (31 * kCellW, 0, statusButtons(), Black, 14);      // long text: squeezed to 14 px per character
    else s.field (0, 31, 9, statusButtons(), Black, -1, Align::Center);
    // tabs
    static const char* tabs[6] = { "Perform", "Patch", "Partial", "Sample", "Disk", "System" };
    s.cellFill (1, 0, 40, 1, White);
    for (int t = 0; t < 6; ++t)
    {
        const int c0 = kTabCol[t], w = (int) std::string (tabs[t]).size();
        const bool active = d->tab == t;
        Col fg = Black; int bg = -1;
        if (active) { bg = Red; fg = White; }
        if (overlay == Overlay::Init || overlay == Overlay::Cmd || (overlay == Overlay::TabMenu && menuTab == 6) || (pageId == "LoopSmooth" && lsWide) || (pageId == "Sampling" && sampSt != SampSt::Idle) || pageId == "PerfQS" || pageId == "QLoadSel" || (pageId == "LoopSmooth" && qsLoop) || (tsLike() && tsSearch) || (pageId == "BitConvert" && bcSearch) || ((pageId == "Truncate" || pageId == "AreaErase") && trSearch) || (pageId == "CutSplice" && csSearch) || sysDump || selPatch || svDialog() || overlay == Overlay::Jump || overlay == Overlay::SelectDrive || overlay == Overlay::SelectTarget || overlay == Overlay::SelectVolId || overlay == Overlay::FileInfo || overlay == Overlay::VolInfo || overlay == Overlay::SoloMute || overlay == Overlay::PartMap || (overlay == Overlay::TabMenu && menuTab == t)) { fg = Cyan; if (active) bg = -1; }
        if (overlay == Overlay::None && tabLive() && tabAt (mx, my) == t) { if (active) { bg = White; fg = Red; } else { bg = Black; fg = White; } }              // mouse over: the tab is shown inverted
        if (bg >= 0) s.cellFill (1, c0, w, 1, (Col) bg);
        s.text (1, c0, tabs[t], fg);
        if (t < 5) s.text (1, c0 + w, "\005", Black);
    }
    s.cellFill (2, 0, 40, 1, Black);
    if (pageId == "SysMIDI" && (sysDump || sysDone))                                     // photos: "!!Now Transmitting" / "!!Complete" (yellow) in the message line
    {
        for (int xo : { 2, 10 }) { s.fill (2 * kCellW + xo, 2 * kCellH, 2, 5, Yellow); s.fill (2 * kCellW + xo, 2 * kCellH + 6, 2, 1, Yellow); }
        s.text (2, 3, sysDump ? "Now Transmitting" : "Complete", Yellow);
    }
    if (pageId == "DiskLoad" && (ldSt == LdSt::Scan || ldSt == LdSt::Please || ldSt == LdSt::Working))
    {
        for (int xo : { 2, 10 }) { s.fill (2 * kCellW + xo, 2 * kCellH, 2, 5, Yellow); s.fill (2 * kCellW + xo, 2 * kCellH + 6, 2, 1, Yellow); }
        if (ldSt == LdSt::Please) { s.text (2, 3, "Please, Disk No.", Yellow); s.text (2, 20, std::to_string (ldDiskNo + 1), White); }
        else { s.text (2, 3, "Now Working", Yellow); if (ldSt == LdSt::Working) s.field (2, 21, 3, std::to_string (ldCount), White, -1, Align::Right); else s.text (2, 19, "\x91\x91\x92\x91\x94", White); }
    }
    if (pageId == "DiskSave" && svSt == SvSt::PleaseDisk1)                                            // "!!Please, Disk No. 1" (photo 18.12. 13:44, as Disk Load)
    {
        for (int xo : { 2, 10 }) { s.fill (2 * kCellW + xo, 2 * kCellH, 2, 5, Yellow); s.fill (2 * kCellW + xo, 2 * kCellH + 6, 2, 1, Yellow); }
        s.text (2, 3, "Please, Disk No.", Yellow); s.text (2, 20, "1", White);
    }
    if (pageId == "DiskSave" && (svSt == SvSt::Working || svSt == SvSt::Formatting || svSt == SvSt::Scan))               // "!!Now Working 149" / "!!Now Formatting 69" (yellow, counter white)
    {
        for (int xo : { 2, 10 }) { s.fill (2 * kCellW + xo, 2 * kCellH, 2, 5, Yellow); s.fill (2 * kCellW + xo, 2 * kCellH + 6, 2, 1, Yellow); }
        s.text (2, 3, svSt == SvSt::Formatting ? "Now Formatting" : "Now Working", Yellow);
        if (svSt == SvSt::Scan) s.text (2, 19, "\x91\x93\x92\x92\x92", White);                      // arrows of the scan: left, right, up, up, up (photo)
        else if (svSt == SvSt::Working) { if (svNext > 0 && ! svHd) s.field (2, 21, 3, std::to_string (svCount), White, -1, Align::Right); }   // photo 18.12. 13:41:24: no counter before the first file
        else s.text (2, 21, std::to_string (svFmt), White);
    }
    // title row
    s.cellFill (3, 0, 40, 1, White);
    s.text (3, 1, title(), Black);
    const bool com = comLive() || (titleDim() && pageId != "DiskLoad" && pageId != "DiskSave" && pageId != "SysLDSV" && pageId != "PerfQS" && pageId != "CopyMidiEQ");      // Copy MIDI/EQ: Com greyed (photo)
    const Col dimc = Cyan;
    s.text (3, 19, "\005", Black); s.text (3, 25, "\005", Black); s.text (3, 30, "\005", Black); s.text (3, 35, "\005", Black);
    const int hf = overlay == Overlay::None && ! ldDialog() && ! svDialog() && ! ascii && ! selSample && ! selPatch ? fieldAt (mx, my) : -1;      // mouse over a title button: black bar, white text (screenshots of the real unit)
    auto btn = [&] (int idx, int col, int w, const std::string& txt, Col fg, bool off)
    {
        const bool h = hf == idx && ! off;
        if (h) s.cellFill (3, col, w, 1, fg == Red ? Red : Black);                       // inverted: the text colour becomes the bar (Mark/Jump/Com black, the red Pform/Sampl button red), the text white
        s.field (3, col, w, txt, h ? White : fg, -1, Align::Center);
    };
    btn (0, 20, 5, selPatch && patPart != -2 && patPart != -4 ? "Patch" : (svSt == SvSt::CantExec && dfSt != 4) || tsSt == 1 || dfSt == 2 ? "Muted" : pageId == "Sampling" && sampSt != SampSt::Done ? "Muted" : sysDump ? (sysDump == 3 ? "Pform" : "Muted") : pageId == "SysMIDI" && envFieldAt (mx, my) == 246 ? "Sampl" : d->first, Red, false);          // photos: MIDI dump Muted / Pform, pointer on the sample source: Sampl
    btn (1, 26, 4, "Mark", dim ? dimc : Black, dim);
    btn (2, 31, 4, "Jump", dim ? dimc : Black, dim);
    btn (3, 36, 4, "Com", (! com || dim) ? dimc : Black, ! com || dim);
}

void Ui::drawKeys (Screen& s, const std::vector<std::string>& labels) const
{
    shownKeys = labels;
    for (size_t k = 0; k < labels.size() && k < 5; ++k)
    {
        const int c0 = (int) k * 8;
        const std::string& l = labels[k];
        const bool hov = overlay == Overlay::None && keyAt (mx, my) == (int) k && keyLive ((int) k);       // mouse over: the key is shown inverted
        const Col bg = hov ? Black : (l == "---" ? Cyan : White), fg = hov ? (l == "---" ? Cyan : White) : Black;
        if (l == "\002---" || l == "---") { s.cellFill (24, c0, 7, 1, bg); s.field (24, c0, 7, "---", fg, -1, Align::Center); }          // "\002---": key that exists but has no function now (grey)
        else
        {
            s.cellFill (24, c0, 7, 1, bg);
            if (l.compare (0, 5, "\001MIDI") == 0 && l.size() == 8)   // checkbox label: proportional glyph origins measured from the photo
            {
                static const int ox[8] = { 0, 14, 26, 40, 50, 64, 80, 96 };
                for (int i = 0; i < 8; ++i) { if (l[(size_t) i] == 'D') narrowD (s, c0 * kCellW + ox[i], 24 * kCellH, fg); else s.textPx (c0 * kCellW + ox[i], 24 * kCellH, std::string (1, l[(size_t) i]), fg, 16); }
            }
            else if (l == "\001AllOn" || l == "\001AllOff")   // check box + proportional letters (glyph origins measured from the Listen Delete photos)
            {
                static const int ox[7] = { 0, 13, 25, 34, 48, 64, 80 };
                for (size_t i = 0; i < l.size(); ++i) s.textPx (c0 * kCellW + ox[i], 24 * kCellH, std::string (1, l[i]), fg, 16);
            }
            else if (pageId == "Sampling" && l == "New") s.textPx (c0 * kCellW + 32, 24 * kCellH, l, fg, 16);     // photo: ink 34.2..79.9 -> origin 32 (centred)
            else if (pageId == "Sampling" && l == "Ready") s.textPx (c0 * kCellW + 17, 24 * kCellH, l, fg, 16);
            else if (pageId == "Sampling" && (l == "Retry" || l == "Next")) s.textPx (c0 * kCellW + 17, 24 * kCellH, l, fg, 16);   // photo 17.12. 16:47: ink 18-20 px into the key
            else if (pageId == "Sampling" && l == "End") s.textPx (c0 * kCellW + 33, 24 * kCellH, l, fg, 16);                       // photo 17.12. 16:47: ink 34-36 px into the key   // photo: ink 275.8..351.4 -> origin 17 into the key
            else if (pageId == "LoopSmooth" && l == "Mono") s.textPx (c0 * kCellW + 17, 24 * kCellH, l, fg, 16);
            else if (l == "Exit" || l == "Loop" || l == "Trun") s.textPx (c0 * kCellW + 17, 24 * kCellH, l, fg, 16);   // photo: Exit starts 17 px into the key
            else if ((int) l.size() >= 8 || l[0] == '\001') s.textPx (c0 * kCellW, 24 * kCellH, l, fg, l.size() >= 8 ? 14 : 16);   // long labels are squeezed into the key
            else if (l == "Exec" && (isSampleOpPage() || pageId == "Truncate" || pageId == "LoopSmooth")) s.textPx (c0 * kCellW + 17, 24 * kCellH, l, fg, 16);   // photos of the Sample pages: Exec starts 17 px into the key
            else if (l == "Exec") s.textPx (c0 * kCellW + 24, 24 * kCellH, l, fg, 16);   // centred in the key (4 chars of 16 px in 112 px)
            else if (l == "Set") s.textPx (c0 * kCellW + 49, 24 * kCellH, l, fg);
            else s.text (24, c0, l, fg);
        }
    }
}

// The 88 keys (measured on the real screen): black outline y159 and y174, white keys y160-173 (8 px pitch, 1 px black separator at x = 119, 127 ...),
// black keys 6 px wide centred on the separator, 8 px long (y159-166).
void Ui::drawKeyRow (Screen& s) const
{
    s.fill (kKbX - 2, kKbY, kKbW + 2, kKbH, Black);                  // outline x110-527 (2 px at the sides like the 1 px at top and bottom), y159-174
    s.fill (kKbX, kKbY + 1, kKbW - 2, kKbH - 2, White);
    for (int w = 1; w < 52; ++w) s.fill (kKbX + w * 8 - 2, kKbY + 1, 2, kKbH - 2, Black);     // separators 2 px (x118-119, 126-127 ...)
    static const bool blackAfter[7] = { true, true, false, true, true, true, false };
    for (int w = 0; w < 51; ++w)
        if (blackAfter[(w + 5) % 7]) s.fill (kKbX + w * 8 + 4, kKbY, 6, 8, Black);   // black key 6 px wide (x116-121), 8 px long
}

void Ui::drawKeyboard (Screen& s) const
{
    const bool over = onKeyboard (mx, my) && overlay == Overlay::None && ! selPatch && ! ascii && ! selSample;
    const Col fr = over ? Magenta : Black;                           // frame: dark (black) normally, magenta while the mouse is over it
    s.fill (94, 144, 450, 40, fr); s.fill (96, 145, 446, 38, Blue);        // frame y144-183, x94-95 / 542-543 (measured on the photo of Listen Delete 08.12.); lines: 1 px horizontal = 2 px vertical (the pixels are 2.25 times higher than wide)
    const int dy = 0;                                                               // (tried 3 on the Play page: range bar directly on the keys; reverted on request 05.12.)
    if (pageId != "PartialCommon")                                                  // photo: Partial Common shows the plain keys without range bar
    {
        s.fill (110, 149 + dy, 418, 7, Black); s.fill (112, 154 + dy, 414, 1, White);   // range bar (as on the Patch Split page)
        s.fill (112, 150 + dy, 414, 3, splitDemo && pageId == "PerfPlay1" ? Yellow : White);
    }
    if (isQs())                                                                      // Performance / Patch Quick Sampling (photo): yellow ranges of the partials, red = partial under the note, cyan line with end ticks over it
    {
        auto xs = [] (int i) { return 112 + i * 414 / 88; };
        int pi, pt, lo, hi; const bool dat = qsData (pi, pt, lo, hi);
        if (dat && pi >= 0)
        {
            const auto& km = mem().patchKey[(size_t) pi];
            for (int i = 0; i < 88;)
            {
                if (km[(size_t) i] < 0) { ++i; continue; }
                int j = i; while (j + 1 < 88 && km[(size_t) (j + 1)] == km[(size_t) i]) ++j;
                const bool sel = pt >= 0 && km[(size_t) i] == pt && i + 21 >= lo && j + 21 <= hi;
                s.fill (xs (i), 150, xs (j + 1) - xs (i), 3, sel ? Red : Yellow);
                s.fill (xs (i) - 1, 150, 2, 3, Black); s.fill (xs (j + 1) - 1, 150, 2, 3, Black);
                i = j + 1;
            }
            if (pt >= 0) { const int a = xs (lo - 21), b = xs (hi - 20); s.fill (a, 147, b - a, 1, Cyan); s.fill (a, 146, 2, 3, Cyan); s.fill (b - 2, 146, 2, 3, Cyan); }
        }
        else
        {
            s.fill (112, 150, 414, 3, Black);
            s.fill (xs (qsLo - 21), 150, xs (qsHi - 21 + 1) - xs (qsLo - 21), 3, Red);
            s.fill (112, 147, 414, 1, Cyan); s.fill (112, 146, 2, 3, Cyan); s.fill (524, 146, 2, 3, Cyan);
        }
        const int cx = (xs (qsNote - 21) + xs (qsNote - 20)) / 2; s.fill (cx - 4, 156, 8, 2, Cyan);
    }
    if (! splitDemo && playCount() > 0 && pageId == "PerfPlay1")
    {   // split display of the patch of the displayed part: yellow = keys that have a partial, black separators between partials; dots in the thin line where a partial has velocity layers
        const auto& v = mem();
        const int dp = selPart >= 0 ? selPart : 0, pt = part[dp].patch;
        if (pt >= 0 && pt < (int) v.patchKey.size())
        {
            const auto& km = v.patchKey[(size_t) pt];
            auto xs = [] (int i) { return 112 + i * 414 / 88; };
            for (int i = 0; i < 88;)
            {
                if (km[(size_t) i] < 0) { ++i; continue; }
                int j = i; while (j + 1 < 88 && km[(size_t) (j + 1)] == km[(size_t) i]) ++j;
                s.fill (xs (i), 150 + dy, xs (j + 1) - xs (i), 3, Yellow);
                s.fill (xs (i) - 1, 150 + dy, 2, 3, Black); s.fill (xs (j + 1) - 1, 150 + dy, 2, 3, Black);
                for (int k = i; k <= j; ++k)       // photo 09.12. (Play, part 8 = drum patch): key of type Mono/Excl = black 6 px cell in the thin line (x of the key marker) with a yellow 2 px dot in the middle
                    if (pt < (int) v.patchInfo.size() && v.patchInfo[(size_t) pt].type[k] != 0)
                    {
                        static const int idx[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
                        static const bool blk[12] = { false, true, false, true, false, false, true, false, true, false, true, false };
                        const int n = k + 21, sm = (n - 12) % 12, w = (n - 12) / 12 * 7 + idx[sm] - 5, x = kKbX + w * 8 + (blk[sm] ? 4 : 0);
                        s.fill (x, 154 + dy, 6, 1, Black); s.fill (x + 2, 154 + dy, 2, 1, Yellow);
                    }
                i = j + 1;
            }
        }
    }
    if (splitDemo && pageId == "PerfPlay1") for (int g : { 176, 216, 248, 280, 308, 340, 374, 411 }) s.fill (g, 150 + dy, 2, 3, Black);   // split ranges of the part's patch
    if (pageId == "PatchSplit") drawSplitBar (s);
    // keys
    drawKeyRow (s);
    if (heldExt && heldNote < 0)                                                     // notes arriving by MIDI light their keys (red marker)
        for (int n = 21; n <= 108; ++n)
            if (heldExt (kbCh(), n))
            {
                static const int idx[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
                static const bool blk[12] = { false, true, false, true, false, false, true, false, true, false, true, false };
                const int sm = (n - 12) % 12, w = (n - 12) / 12 * 7 + idx[sm] - 5;
                s.fill (kKbX + w * 8 + (blk[sm] ? 4 : 0), blk[sm] ? 163 : 169, 6, 3, Red);
            }
    const int note = heldNote >= 0 ? heldNote : (over ? noteAt (mx, my) : -1);
    if (note >= 21 && note <= 108)
    {
        // marker of the key under the mouse: 6x3 px box in the lower end of the key, cyan; red while the key is pressed (measured on the real screen)
        static const int idx[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
        static const bool blk[12] = { false, true, false, true, false, false, true, false, true, false, true, false };
        const int sm = (note - 12) % 12, w = (note - 12) / 12 * 7 + idx[sm] - 5;
        s.fill (kKbX + w * 8 + (blk[sm] ? 4 : 0), blk[sm] ? 163 : 169, 6, 3, heldNote >= 0 ? Red : Cyan);
        // patch of the displayed part and the note name, inside the frame under the keys
        const bool dm = splitDemo;
        std::string pn, pnm;
        if (pageId == "PatchSplit" && patchHave())
        {
            const auto& v = mem(); const size_t pi = (size_t) std::max (0, std::min ((int) v.patchInfo.size() - 1, curPatch));
            const int pa = pi < v.patchKey.size() ? v.patchKey[pi][(size_t) (note - 21)] : -1;
            if (pa >= 0 && pa < (int) v.partials.size()) { pn = std::to_string (pa + 1); pnm = v.partials[(size_t) pa].name; }
        }
        bool playHave = false;
        if (pageId == "PerfPlay1" && ! dm && playCount() > 0)       // photo 09.12.: Play shows the partial under the mouse key of the patch of the displayed part: "[ n Partial name ] [Note]"
        {
            const auto& v = mem(); const int dp = selPart >= 0 ? selPart : 0, pt = part[dp].patch;
            if (pt >= 0 && pt < (int) v.patchKey.size())
            {
                const int pa = v.patchKey[(size_t) pt][(size_t) (note - 21)];
                if (pa >= 0 && pa < (int) v.partials.size()) { pn = std::to_string (pa + 1); pnm = v.partials[(size_t) pa].name; playHave = true; }
            }
        }
        // one line, one pixel row higher than the character row (y175): the glyphs end right above the frame line (y182), nothing is covered, no free row
        {
            std::string a = dm ? std::string (1, (char) (15 + 1)) : pn; a = std::string (3 - std::min<size_t> (3, a.size()), ' ') + a;
            std::string b = dm ? "M.C:Pop Grand" : pnm.empty() ? "----------------" : pnm;
            if (pageId == "PerfPlay1" && ! dm && ! playHave) { a = "-- "; b = "------Off-------"; }          // no partial under the key (photo 09.12.)
            b.resize (16, ' ');
            const int dp = selPart >= 0 ? selPart : 0;
            const bool havePatch = dm || (pageId == "PatchSplit" ? patchHave() : pageId == "PerfPlay1" ? playCount() > 0 : playCount() > 0 && part[dp].patch >= 0);      // photo 09.12.: Play without a partial under the key: "[-- ------Off-------] [A_0]"      // no patch (or sample) yet: only the note value, no dashes
            const std::string grp = havePatch ? "[" + a + b + "]" : std::string (21, ' ');
            s.textPx (7 * kCellW, 175, grp + " [" + noteName (note) + "]", Yellow, kCellW);
        }
    }
}

// mouse over the cyan document symbol (measured on a photo of the real unit): the whole cell is a cyan frame (2 px at the sides, 1 row above / below) around a field in the background blue
// that holds the document filled in cyan (cut corner at the top right; the green of the photo is cyan, palette)
static std::string usedStr (double sec)       // Used time of a volume / performance, rounded to 0.1 s
{
    const int t = (int) std::floor (sec * 10.0 + 0.5);
    return std::to_string (t / 10) + "," + std::to_string (t % 10);
}
static void symbolHoverAt (Screen& s, int x0, int y0)
{
    s.setThin (y0); s.setThin (y0 + 7);                                   // top / bottom frame line: 2 px like all other lines (not the 3 px of an edge row)
    s.fill (x0, y0, 16, 8, Blue); s.textPx (x0, y0, "\x03", Cyan);        // mouse-over symbol: glyph code 3 -> FontS760Sym.inc (28 is the narrow "13" of the OS font, 0x7f a ROM glyph)
}
static void symbolHover (Screen& s, int y0) { symbolHoverAt (s, 0, y0); }

void Ui::drawPerformHeader (Screen& s) const
{
    const bool d = splitDemo;
    { const int pn = playCount() > 0 ? curPerf + 1 : 1; s.text (4, 0, "\004", Cyan); s.text (4, 1, std::string ("[") + (pn < 10 ? " " : "") + std::to_string (pn) + "]", White); }       // [ n]: 2 wide, name from column 5 (all photos)
    if (d) s.text (4, 5, "M.C:Micro-Comp 2", White);
    else if (playCount() > 0) s.text (4, 5, mem().perfNames[(size_t) std::min ((int) mem().perfNames.size() - 1, curPerf)].substr (0, 16), White);
    else { s.text (4, 5, "-", White); s.text (4, 8, ":", White); s.text (4, 20, "1", White); }
    s.text (4, 24, "Master Level", Yellow); s.field (4, 37, 3, "127", White, -1, Align::Right);
    s.text (5, 1, "Used:", Cyan); s.field (5, 6, 8, d ? "22,6sec" : (playCount() > 0 ? usedStr (volSec()) + "sec" : "0,0sec"), Cyan, -1, Align::Right); s.text (5, 15, "PG#:", Yellow); s.text (5, 20, playCount() > 0 ? std::to_string (curPerf + 1) : "1", White);
}

// narrow number glyphs of the OS font: 0-9 = 0x0f-0x18, 10-16 = 0x19-0x1f (one cell)
static std::string smallNum (int n)
{
    if (n >= 0 && n <= 9) return std::string (1, (char) (0x0f + n));
    if (n >= 10 && n <= 16) return std::string (1, (char) (0x19 + n - 10));
    std::string r; for (char ch : std::to_string (n)) r += (char) (0x0f + (ch - '0')); return r;
}

// sample number in the narrow OS digits (0x0f = 0 ... 0x18 = 9), right-aligned in w cells (textOs: reaches code 0x0f, which text() would take for the bold narrow nine)
static void sampleNo (Screen& s, int row, int col, int w, int n, Col fg)
{
    std::string codes; for (char ch : std::to_string (n)) codes += (char) (0x0f + (ch - '0'));
    s.textOs (row, col + w - (int) codes.size(), codes, fg);
}

void Ui::drawPerformPlay (Screen& s) const
{
    const bool d = splitDemo;
    drawPerformHeader (s);
    // page bar (Supplemental Manual p.12: "click in the blank squares on the scroll bar below the Master Level display", pages 1-6): 6 squares of 32 px,
    // the square of the shown page filled (page 1 measured on the photos: 448-481; the other pages GUESS: same width, shifted by 32 px)
    s.fill (448, 41, 192, 1, Cyan); s.fill (448, 46, 192, 1, Cyan);
    s.fill (638, 42, 2, 4, Cyan);
    for (int x : { 478, 510, 542, 574, 606 }) s.fill (x, 42, 4, 4, Cyan);
    { const int x0 = ppPage == 1 ? 448 : 446 + 32 * (ppPage - 1); s.fill (x0, 42, std::min (640 - x0, ppPage == 1 ? 34 : 36), 4, Cyan); }
    if (ppBarAt (mx, my) >= 0 && ppBarAt (mx, my) != ppPage - 1) { const int x0 = 448 + 32 * ppBarAt (mx, my); s.fill (x0 + 2, 42, 28, 4, White); }   // GUESS: square under the mouse
    s.cellFill (6, 0, 24, 1, Yellow); s.textOs (6, 0, "\x02\x03\x04\x05\x06", Blue); s.text (6, 6, "No.", Blue); s.text (6, 11, "Patch Name", Blue);
    static const char* const ppHead[6] = { "[Lev][Pan][Out]", "Lev Pan Out Pri", "Oct Cor Fin A.F", "C.Off Reso Vel ", "Attack  Release", "L.P U.P L.W U.W" };   // OS records Perform Play 1-6
    s.cellFill (6, 25, 15, 1, Yellow); s.text (6, 25, ppHead[std::max (0, std::min (5, ppPage - 1))], Blue);
    static const char* names[10] = { "M.C:Pop Grand", "M.C:Fingered", "M.C:Bang & Crash", "M.C:Strings Econ", "M.C:Suzzane bass", "M.C:Suzzane bass", "M.C:Vox-Space", "M.C:JUNO B81 Str", "M.C:W/S RockGt 1", "M.C:W/S RockGt 2" };
    static const int chans[10] = { 1, 2, 10, 3, 4, 5, 6, 7, 8, 9 };
    static const int progs[10] = { 1, 2, 3, 4, 5, 5, 7, 8, 9, 10 };
    const int nParts = kbdOn ? 8 : 16;
    const int fl = playCount();
    for (int p = topPart(); p < std::min (16, topPart() + nParts); ++p)
    {
        const int r = 7 + p - topPart();
        if (partsOn())                                                            // parts (from the loaded floppy, or the defaults without a disk)
        {
            const bool on = ! playName (p).empty(), cur = p == hovPart && partField (mx) == 1;          // row mark only over the patch itself; over Ch / Lev / Pan / Out the patch stays white (user 15.12. 10:17)
            s.text (r, 0, "\004", Cyan); { std::string pn = std::string (p < 9 ? "0" : "") + std::to_string (p + 1), g; for (char ch : pn) g += (char) (6 + (ch - '0')); const bool hn = onPartNum (mx, my) && my / kCellH == r; if (hn) s.cellFill (r, 1, 2, 1, White); s.text (r, 1, g, hn ? Blue : White); }       // GUESS 11.12.: part number lit like the other fields
            s.field (r, 3, 2, chanStr (p), White, -1, Align::Right);
            if (on)
            {
                if (cur) s.cellFill (r, 6, 18, 1, White);
                s.field (r, 6, 2, smallNum (part[p].patch + 1), cur ? Black : White, -1, Align::Right);
                s.text (r, 8, playName (p).substr (0, 16), cur ? Black : White);
            }
            else { if (cur) s.cellFill (r, 6, 18, 1, White); s.text (r, 8, "------Off-------", cur ? Black : White); }      // empty / Off part: the same row mark as a named patch (user 11.12.)
            {   // red dot after the channel number while a note arrives on the MIDI channel of the part (or the on-screen keyboard plays it)
                const int c0 = playChan (p) - 1;
                const bool chOn = p >= 32 || ! cuOff[p];                                      // MIDI Ch Off ("--"): the part receives nothing, so no dot (user 15.12. 12:53)
                bool act = chOn && heldNote >= 0 && c0 == kbCh();
                if (chOn && ! act && heldExt) for (int n = 21; n <= 108 && ! act; ++n) act = heldExt (c0, n);
                if (act) redDot (s, 5, r);
            }
            if (ppPage > 1)                                                       // pages 2-6: patch values of the part (page 6: key range of the part); columns under the labels GUESS
            {
                const bool hvRow = overlay == Overlay::None && ! selSample && ! ascii && my / kCellH == r && keyAt (mx, my) < 0;
                const int hf = hvRow ? ppField (mx) : -1;
                static const int c4[4] = { 25, 29, 33, 37 }, w4[4] = { 3, 3, 3, 3 }, c3[3] = { 25, 31, 36 }, w3[3] = { 5, 4, 3 }, c2[2] = { 25, 33 }, w2[2] = { 6, 7 };
                const int n = ppPage == 4 ? 3 : ppPage == 5 ? 2 : 4;
                for (int f = 0; f < n; ++f)
                {
                    const int c = n == 3 ? c3[f] : n == 2 ? c2[f] : c4[f], w = n == 3 ? w3[f] : n == 2 ? w2[f] : w4[f];
                    const std::string t = ppValue (p, f);
                    if (hf == f && ! t.empty()) { s.cellFill (r, c, w, 1, White); s.field (r, c, w, t, Blue, (int) White, Align::Right); }
                    else s.field (r, c, w, t, White, -1, Align::Right);
                }
                if (hvRow) { const int pf = partField (mx); if (pf == 0 || pf == 1) { s.cellFill (r, pf == 0 ? 3 : 6, pf == 0 ? 2 : 18, 1, White); if (pf == 0) s.field (r, 3, 2, chanStr (p), Blue, (int) White, Align::Right); else if (on) { s.field (r, 6, 2, smallNum (part[p].patch + 1), Blue, (int) White, Align::Right); s.text (r, 8, playName (p).substr (0, 16), Blue); } else s.text (r, 8, "------Off-------", Blue); } }
                continue;
            }
            s.field (r, 26, 3, std::to_string (part[p].lev), White, -1, Align::Right);
            s.field (r, 31, 3, std::to_string (part[p].pan), White, -1, Align::Right);
            s.field (r, 37, 2, std::string (part[p].out < 4 ? std::string (1, (char) ('A' + part[p].out)) : std::to_string (part[p].out - 3)), White, -1, Align::Right);
            if (overlay == Overlay::None && ! selSample && ! ascii && my / kCellH == r && keyAt (mx, my) < 0)          // mouse over an editable value of the part: white field, blue text (like the other pages; no photo of this page, GUESSED)
            {
                const int hf = partField (mx);
                const int c0[5] = { 3, 6, 26, 31, 37 }, w[5] = { 2, 18, 3, 3, 2 };
                if (hf >= 0)
                {
                    s.cellFill (r, c0[hf], w[hf], 1, White);
                    if (hf == 0) s.field (r, 3, 2, chanStr (p), Blue, (int) White, Align::Right);
                    else if (hf == 1) { if (on) { s.field (r, 6, 2, smallNum (part[p].patch + 1), Blue, (int) White, Align::Right); s.text (r, 8, playName (p).substr (0, 16), Blue); } else s.text (r, 8, "------Off-------", Blue); }
                    else if (hf == 2) s.field (r, 26, 3, std::to_string (part[p].lev), Blue, (int) White, Align::Right);
                    else if (hf == 3) s.field (r, 31, 3, std::to_string (part[p].pan), Blue, (int) White, Align::Right);
                    else s.field (r, 37, 2, std::string (part[p].out < 4 ? std::string (1, (char) ('A' + part[p].out)) : std::to_string (part[p].out - 3)), Blue, (int) White, Align::Right);
                }
            }
            continue;
        }
        const bool used = d && p < 10;
        const bool hv0 = overlay == Overlay::None && ! selSample && ! ascii && my / kCellH == r && my >= 0 && keyAt (mx, my) < 0;      // no disk loaded: the row under the mouse is marked too (user 11.12.)
        s.text (r, 0, "\004", Cyan); { std::string pn = std::string (p < 9 ? "0" : "") + std::to_string (p + 1), g; for (char ch : pn) g += (char) (6 + (ch - '0')); s.text (r, 1, g, White); }   // part number in bold narrow digits
        s.field (r, 3, 2, std::to_string (d ? (p < 10 ? chans[p] : p + 1) : p + 1), White, -1, Align::Right);
        if (hv0) s.cellFill (r, 6, 18, 1, White);
        if (used)
        {
            const std::string sd = smallNum (progs[p]);
            s.field (r, 6, 2, sd, hv0 ? Blue : White, -1, Align::Right);                       // program number in small digits
            s.text (r, 8, names[p], hv0 ? Blue : White);
        }
        else if ((d && p == 10) || hv0) { s.cellFill (r, 6, 18, 1, White); s.text (r, 8, "------Off-------", Blue); }   // cursor bar on the first empty part
        else s.text (r, 8, "------Off-------", White);
        if (ppPage > 1) continue;                                                  // pages 2-6 without a patch: no values (GUESS)
        s.field (r, 26, 3, "127", White, -1, Align::Right);
        s.field (r, 31, 3, "0", White, -1, Align::Right);
        s.field (r, 37, 2, "A", White, -1, Align::Right);
    }
    if (onPerfNumber (mx, my) && ! d)         // mouse over number / name of the performance: white bar, blue text (photo 09.12.)
    {
        const int pn = curPerf + 1;
        s.cellFill (4, 1, 20, 1, White);
        s.text (4, 1, std::string ("[") + (pn < 10 ? " " : "") + std::to_string (pn) + "]", Blue);
        s.text (4, 5, mem().perfNames[(size_t) std::min ((int) mem().perfNames.size() - 1, curPerf)].substr (0, 16), Blue);
    }
    if (onPerfSym (mx, my)) symbolHover (s, 4 * kCellH);
    { const int hp = onPartSym (mx, my) - topPart(); if (hp >= 0 && hp < nParts) { const int y0 = (7 + hp) * kCellH; symbolHover (s, y0); } }       // mouse over the symbol of a part: framed, symbol filled (screenshot)
    if (kbdOn) drawPerformFooter (s);
    drawKeys (s, { kbdOn ? "\001KbdOn" : "\001KbdOff", "Q-Samp", "Sol/Mut", "PartMap", "VolInfo" });
}

void Ui::drawPerformFooter (Screen& s) const
{
    const bool d = splitDemo;
    const bool dh = onDisplayPart (mx, my);                                           // mouse over: white bar over "Display Part n", blue text (photo 09.12.)
    if (dh) s.cellFill (16, 1, 14, 1, White);
    s.text (16, 1, "Display", dh ? Blue : Yellow);
    if (d) { s.text (16, 9, "Part 1", Yellow); s.text (16, 18, "1Ch[", Cyan); s.text (16, 22, "M.C:Pop Grand   ", Cyan); s.text (16, 38, "]", Cyan); }
    else if (playCount() > 0) { const int dp = selPart >= 0 ? selPart : 0; s.text (16, 9, "Part " + std::to_string (dp + 1), dh ? Blue : White); s.text (16, 18, chanStr (dp) + "Ch[", Cyan); s.text (16, 18 + (int) chanStr (dp).size() + 3, playName (dp).empty() ? std::string ("------Off-------") : playName (dp).substr (0, 16), Cyan); s.text (16, 38, "]", Cyan); }       // photo 09.12.: right after loading the Display line shows Part 1
    else { s.text (16, 9, "OmniOn", White); s.text (16, 19, "--[----------------]", Cyan); }
    drawKeyboard (s);
}

// thin cyan frame (1 px horizontal, 2 px vertical) with a gap for the title
static void titledBox (Screen& s, int x0, int x1, int y0, int y1, int gapL, int gapR)
{
    s.fill (x0, y0, gapL - x0, 1, Cyan); s.fill (gapR, y0, x1 - gapR + 2, 1, Cyan);
    s.fill (x0, y1, x1 - x0 + 2, 1, Cyan);
    s.fill (x0, y0, 2, y1 - y0 + 1, Cyan); s.fill (x1, y0, 2, y1 - y0 + 1, Cyan);
}

int Ui::brkAt (int x, int y) const                      // Select Drive: drive (0-7) whose "[n]" / "[-]" is under the pointer, -1 none
{
    if (overlay != Overlay::SelectDrive || x < 32 * kCellW || x >= 35 * kCellW || y < 0) return -1;
    const int r = y / kCellH - 9;
    return r >= 0 && r < 8 ? r : -1;
}

int Ui::cdDiscAt (int x, int y) const                   // x < 0: only the row is checked; returns the disk 0-5 of the CD-ROM drive in that row
{
    if (overlay != Overlay::SelectDrive || ! onCd || y < 0) return -1;
    const CdDev c = onCd();
    if (c.id < 0 || c.id > 6 || c.disc < 0) return -1;
    if (y / kCellH - 9 != c.id) return -1;
    if (x >= 0 && (x < 32 * kCellW || x >= 35 * kCellW)) return -1;
    return c.disc;
}

int Ui::cuChan (int p) const { return cuOff[p] ? 0 : p < 16 && playCount() > 0 ? part[p].ch : cuV[p]; }

void Ui::cuSetChan (int p, int v)
{
    v = std::max (0, std::min (16, v));
    const int old = cuChan (p);
    if (v == old) return;
    if (old > 0 && onMidi && p < 16) { const uint8_t m[3] = { (uint8_t) (0xb0 | (old - 1)), 123, 0 }; emitMidi (m, 3); }      // the old channel stops sounding
    if (v == 0) cuOff[p] = true;
    else
    {
        cuOff[p] = false; cuV[p] = v;
        if (p < 16 && playCount() > 0) editPart (p, 0, v - part[p].ch);
    }
    if (p < 16) publishParts();
}

int Ui::cuFieldAt (int x, int y) const
{
    if (pageId != "ChannelConv" || overlay != Overlay::None || x < 0 || y < 0) return -1;
    const int r = y / kCellH, c = x / kCellW;
    if (r >= 9 && r <= 16) for (int b = 0; b < 4; ++b) if (c >= 6 + 9 * b && c <= 9 + 9 * b) return b * 8 + (r - 9);
    if (r == 18 && c >= 26 && c <= 28) return 32;
    if (r == 19 && c >= 26 && c <= 28) return 33;
    if (r == 19 && c >= 34 && c <= 36) return 34;
    if (r == 22 && c >= 1 && c <= 8) return 35;
    return -1;
}

bool Ui::cuEdit (int id, int dir)
{
    if (id >= 0 && id < 32) { const int o = cuChan (id); cuSetChan (id, std::max (0, std::min (16, o + dir))); return cuChan (id) != o; }
    int* v = id == 32 ? &cuCtl : id == 33 ? &cuSrc : id == 34 ? &cuDst : nullptr;
    if (v) { const int o = *v; *v = std::max (0, std::min (16, o + dir)); return *v != o; }
    if (id == 35 && dir > 0) { setPage ("CopyMidiEQ"); return true; }                    // Page< 1 > -> Next: page 2 (Copy MIDI Filter/Equalizer)
    return false;
}

void Ui::cuExec()                                        // Converter: every part on the source channel moves to the destination channel (manual p.5-6)
{
    if (cuSrc == 0) return;
    for (int p = 0; p < 32; ++p) if (cuChan (p) == cuSrc) cuSetChan (p, cuDst);
}

void Ui::cuSort()                                        // Ver.2 "Part Channel Sort": Patch and Part settings in ascending order of MIDI channel, starting with Part 1 (parts 1-16; Off last)
{
    int idx[16]; for (int i = 0; i < 16; ++i) idx[i] = i;
    std::stable_sort (idx, idx + 16, [this] (int a, int b) { const int ca = cuChan (a), cb = cuChan (b); return (ca == 0 ? 99 : ca) < (cb == 0 ? 99 : cb); });
    PartSt np[16]; bool no[16]; int nv[16]; int nc[16];
    for (int i = 0; i < 16; ++i) { np[i] = part[idx[i]]; no[i] = cuOff[idx[i]]; nv[i] = cuV[idx[i]]; nc[i] = cuChan (idx[i]); }
    if (onMidi) for (int c = 0; c < 16; ++c) { const uint8_t m[3] = { (uint8_t) (0xb0 | c), 123, 0 }; emitMidi (m, 3); }
    for (int i = 0; i < 16; ++i) { part[i] = np[i]; cuOff[i] = no[i]; cuV[i] = nv[i]; if (playCount() > 0 && nc[i] > 0) part[i].ch = nc[i]; }
    publishParts();
}

void Ui::drawPageBox (Screen& s, int page, bool hov) const        // "Page< n>" in a cyan frame; mouse over: cyan bar, blue text (photo)
{
    s.fill (10, 173, 140, 1, Cyan); s.fill (10, 186, 140, 1, Cyan); s.fill (10, 173, 2, 14, Cyan); s.fill (148, 173, 2, 14, Cyan);
    if (hov) s.cellFill (22, 1, 8, 1, Cyan);
    const Col c = hov ? Blue : Cyan;
    s.text (22, 1, "Page<", c); s.field (22, 6, 2, std::to_string (page), c, -1, Align::Right); s.text (22, 8, ">", c);
}

int Ui::cmFieldAt (int x, int y) const
{
    if (pageId != "CopyMidiEQ" || overlay != Overlay::None || x < 0 || y < 0) return -1;
    const int r = y / kCellH, c = x / kCellW;
    if ((r == 8 || r == 9) && c >= 3 && c <= 16) return r - 8;                       // 1.MIDI Filter / 2.EQ: bar columns 3-16 (photo)
    if (r == 12 && c >= 3 && c <= 31) return 2;                                      // the whole "Copy to" line is one field (photo)
    if (r == 22 && c >= 1 && c <= 8) return 3;
    return -1;
}

bool Ui::cmEdit (int id, int dir)
{
    cmDone = false;
    if (id == 0 || id == 1) { cmMark[id] = ! cmMark[id]; return true; }
    if (id == 2) { const int o = cmDst; cmDst = std::max (1, std::min (65, o + dir)); return cmDst != o; }
    if (id == 3 && dir < 0) { setPage ("ChannelConv"); return true; }                // Prev
    return false;
}

void Ui::drawCopyMidiEQ (Screen& s) const
{
    drawPerformHeader (s);
    const int hov = cmFieldAt (mx, my);
    s.cellFill (6, 0, 40, 1, Yellow); s.text (6, 1, "[Mark Parameter]", Blue);              // attr b1 (OS): blue on the yellow bar
    const char* const nm[2] = { "1.MIDI Filter", "2.EQ" };
    for (int i = 0; i < 2; ++i)
    {
        if (hov == i) s.cellFill (8 + i, 3, 14, 1, White);                           // mouse over: white bar over columns 3-16, blue text (photo)
        s.text (8 + i, 3, nm[i], hov == i ? Blue : Yellow);
        if (cmMark[i]) s.text (8 + i, 1, "\x90", White);                            // mark: check glyph 0x90, column 1, white (photo)
    }
    if (hov == 2) s.cellFill (12, 3, 29, 1, White);                                  // whole line columns 3-31 white, text blue (photo)
    const Col c3 = hov == 2 ? Blue : Yellow, cv = hov == 2 ? Blue : White;
    s.text (12, 3, "Copy to [", c3); s.text (12, 15, "]", c3);
    s.field (12, 12, 3, cmDst == 65 ? "All" : std::to_string (cmDst), cv, -1, Align::Right);
    if (cmDst != 65)                                                                 // performance name; an empty performance shows "-", ":" and its number like the header line
    {
        const size_t n = playCount() > 0 ? mem().perfNames.size() : 0;
        const std::string nmv = (size_t) cmDst <= n ? mem().perfNames[(size_t) (cmDst - 1)].substr (0, 16) : std::string();
        if (! nmv.empty()) s.text (12, 16, nmv, cv);
        else { s.text (12, 16, "-", cv); s.text (12, 19, ":", cv); s.text (12, 31, std::to_string (cmDst), cv); }
    }
    drawPageBox (s, 2, hov == 3);
    if (cmDone) { s.textPx (26, 16, "!!", Yellow, 8); s.text (2, 3, "Complete", Yellow); }   // after F3 Copy (photo)
    drawKeys (s, { cmAll ? "\001AllOff" : "\001AllOn", "---", " Copy", "---", "VolInfo" });
}

void Ui::drawChannelConv (Screen& s) const
{
    drawPerformHeader (s);
    const int hov = cuFieldAt (mx, my);
    if (hov >= 0 && hov < 32)                                                              // Information: part under the pointer (photo)
    {
        std::string nm = hov < playCount() && ! playName (hov).empty() ? playName (hov).substr (0, 16) : std::string ("------Off-------");
        nm.resize (16, ' ');
        s.text (7, 1, "Information Part(" + std::string (hov < 9 ? " " : "") + std::to_string (hov + 1) + ")[" + nm + "]", Cyan);
    }
    else s.text (7, 1, "Information Part(--)[----------------]", Cyan);
    for (int b = 0; b < 4; ++b)
        for (int r = 0; r < 8; ++r)
        {
            const int p = b * 8 + r, row = 9 + r, c0 = 6 + 9 * b, v = cuChan (p);
            s.field (row, c0 - 3, 2, std::to_string (p + 1), Yellow, -1, Align::Right);
            s.text (row, c0 - 1, ":", Yellow);
            if (p == hov) s.cellFill (row, c0, 4, 1, White);
            s.field (row, c0, 4, (v == 0 ? std::string ("--") : std::to_string (v)) + "ch", p == hov ? Blue : White, -1, Align::Right);
            if (cuSrc > 0 && v == cuSrc)                                                    // round mark at the parts that sit on the channel to be converted
            redDot (s, 2, row);
        }
    auto val = [&] (int row, int col, int id, int v)
    {
        s.text (row, col - 1, "[", Yellow); s.text (row, col + 3, "]", Yellow);
        if (hov == id) s.cellFill (row, col, 3, 1, White);
        s.field (row, col, 3, v == 0 ? "Off" : std::to_string (v), hov == id ? Blue : White, -1, Align::Right);
    };
    s.text (18, 2, "MIDI Control Channel", Yellow); val (18, 26, 32, cuCtl);
    s.text (19, 2, "MIDI Channel Converter", Yellow); val (19, 26, 33, cuSrc);
    s.text (19, 31, "\x93", Yellow); val (19, 34, 34, cuDst);
    drawPageBox (s, 1, hov == 35);
    drawKeys (s, { "---", "Ch Sort", " Exec", "---", "VolInfo" });
}

int Ui::dlAt (int x, int y) const
{
    if (pageId != "ListenDelete" || overlay != Overlay::None || x < 0 || y < 0) return -1;
    const int r = y / kCellH - 11, c = x / kCellW;
    if (r < 0 || r > 3) return -1;
    if (c >= 1 && c <= 24) return (c - 1) / 3 * 4 + r;
    if (c >= 27 && c <= 38) return 32 + (c - 27) / 3 * 4 + r;
    return -1;
}

bool Ui::dlAllChecked() const
{
    for (bool b : dlIgn) if (! b) return false;
    for (bool b : dlCh) if (! b) return false;
    return true;
}

void Ui::dlAllSet (bool on) { for (bool& b : dlIgn) b = on; for (bool& b : dlCh) b = on; }

void Ui::dlLogNote (int ch0, int note)
{
    if (! dlRun) return;
    const auto& v = mem();
    if (dlLog.size() < v.patchKey.size()) dlLog.resize (v.patchKey.size(), std::array<bool, 88> {});
    for (int p = 0; p < playCount() && p < 16; ++p)
    {
        if (dlIgn[p] || cuOff[p] || part[p].ch - 1 != ch0 || dlCh[ch0 & 15]) continue;
        const int pt = part[p].patch;
        if (pt < 0 || pt >= (int) v.patchKey.size()) continue;
        const int oct = pt < (int) v.patchInfo.size() ? v.patchInfo[(size_t) pt].octave : 0;
        const int key = note + 12 * oct;
        if (key >= 21 && key <= 108) dlLog[(size_t) pt][(size_t) (key - 21)] = true;
        if (dlInfo < 0) dlInfo = p;
    }
}

// Exec (manual Adv. p.6-5): F1 All = every patch in memory (never played -> initialized), F2 Sounded = only patches that got a Note On; keys that were not played lose
// their partial; a patch without any partial left is initialized. Ver.2 "Delete Partials and Samples" Yes: partials / samples no patch uses any more are initialized (memory freed).
void Ui::dlExec (bool del)
{
    if (! memLoaded) { if (floppy.volumes.empty()) return; memVol = floppy.volumes[0]; memLoaded = true; }
    DiskVolume& v = memVol; const std::string sp (16, ' ');
    if (dlLog.size() < v.patchKey.size()) dlLog.resize (v.patchKey.size(), std::array<bool, 88> {});
    for (size_t pt = 0; pt < v.patchKey.size(); ++pt)
    {
        bool played = false; for (bool b : dlLog[pt]) played = played || b;
        if (! played && dlTarget == 1) continue;                                                                 // Sounded: untouched patches stay
        auto& km = v.patchKey[pt];
        for (size_t k = 0; k < 88; ++k) if (! dlLog[pt][k]) km[k] = -1;
        bool any = false; for (auto x : km) any = any || x >= 0;
        if (! any)                                                                                               // nothing left: the patch is initialized
        {
            if (pt < v.patchNames.size()) v.patchNames[pt] = sp;
            if (pt < v.patchInfo.size()) v.patchInfo[pt] = DiskVolume::PatchInfo();
            if (pt < v.patchPc.size()) v.patchPc[pt] = (int) pt;
        }
    }
    if (del)
    {
        std::vector<bool> usedPa (v.partials.size(), false), usedSm (v.samples.size(), false);
        for (const auto& km : v.patchKey) for (auto x : km) if (x >= 0 && x < (int) usedPa.size()) usedPa[(size_t) x] = true;
        for (size_t i = 0; i < v.partials.size(); ++i)
        {
            if (! usedPa[i]) { if (! v.partials[i].name.empty() && v.partials[i].name != sp) { v.partials[i] = DiskVolume::Partial(); v.partials[i].name = sp; } continue; }
            for (int s = 0; s < 4; ++s) if (v.partials[i].smp[s] >= 0 && v.partials[i].smp[s] < (int) usedSm.size()) usedSm[(size_t) v.partials[i].smp[s]] = true;
        }
        for (size_t i = 0; i < v.samples.size(); ++i)
        {
            if (usedSm[i]) continue;
            const bool partner = (i > 0 && usedSm[i - 1]) || (i + 1 < usedSm.size() && usedSm[i + 1]);           // GUESS: a stereo partner (-L / -R) of a used sample stays
            if (! partner || v.samples[i].pcm.empty()) { auto& q = v.samples[i]; if (! q.pcm.empty() || (! q.name.empty() && q.name != sp)) { q = DiskVolume::Smp(); q.name = sp; } }
        }
    }
    dlLog.clear(); dlInfo = -1;
    initRecalc();
    if (onSound) onSound (std::make_shared<const DiskVolume> (v));
    publishParts();
}

bool Ui::dlPoll()
{
    for (int p = 0; p < playCount() && p < 32; ++p)
    {
        const int c0 = playChan (p) - 1;
        if (dlIgn[p] || dlCh[c0 & 15] || (p < 32 && cuOff[p])) continue;
        bool act = heldNote >= 0 && c0 == kbCh() && p == (selPart >= 0 ? selPart : 0);
        if (! act && heldExt) for (int n = 21; n <= 108 && ! act; ++n) act = heldExt (c0, n);
        if (act) { const bool ch = dlInfo < 0; dlInfo = p; return ch; }
    }
    return false;
}

void Ui::drawListenDelete (Screen& s) const
{
    drawPerformHeader (s);
    {   // manual (Advanced p.5-5): with the cursor at Ignore-Part the Part number and Patch name are displayed
        const int hp = dlAt (mx, my);
        if (hp >= 0 && hp < 32)
        {
            std::string nm = hp < playCount() && ! playName (hp).empty() ? playName (hp).substr (0, 16) : std::string ("------Off-------");
            nm.resize (16, ' ');
            s.text (7, 1, "Information Part(" + std::string (hp < 9 ? " " : "") + std::to_string (hp + 1) + ")[" + nm + "]", Cyan);
        }
        else s.text (7, 1, "Information Part(--)[----------------]", Cyan);
    }
    titledBox (s, 10, 404, 77, 122, 96, 320);
    s.text (9, 7, "Ignore -Part", Yellow);
    titledBox (s, 426, 626, 77, 122, 448, 608);
    s.text (9, 29, "-MIDI Ch", Yellow);
    const int hov = dlAt (mx, my);
    for (int r = 0; r < 4; ++r)
        for (int k = 0; k < 12; ++k)
        {
            const int id = k < 8 ? r + 4 * k : 32 + r + 4 * (k - 8), c0 = k < 8 ? 1 + 3 * k : 27 + 3 * (k - 8);
            const bool on = id < 32 ? dlIgn[id] : dlCh[id - 32], h = id == hov;       // item = check cell + number (3 cells); mouse over: white cells, blue text
            if (h) s.cellFill (11 + r, c0, 3, 1, White);
            if (on) s.text (11 + r, c0, "\x90", h ? Blue : White);                  // check mark: glyph 0x90 of the ROM font
            s.field (11 + r, c0 + 1, 2, std::to_string ((id < 32 ? id : id - 32) + 1), h ? Blue : White, -1, Align::Right);
        }
    if (dlSt == 2) { s.textPx (26, 16, "!!", Red, 8); s.text (2, 3, "Stop: GoOn/Cancel/Exec", Red); }          // wording GUESS (manual: F1 GoOn, F2 Cancel, F3 Exec)
    if (dlSt == 3) { s.textPx (26, 16, "!!", Red, 8); s.text (2, 3, "Target Patch ?", Red); }                   // manual p.6-5: "Target Patch" (look GUESS)
    if (dlSt == 4) { s.textPx (26, 16, "!!", Red, 8); s.text (2, 3, "Delete Partials and Samples ?", Red); }    // Ver.2 question (manual Supplemental)
    if (dlSt == 5) { s.textPx (26, 16, "!!", Red, 8); s.text (2, 3, "Complete", Red); }
    if (dlRun && dlInfo < 0 && dlBlink) { s.textPx (26, 16, "!!", Red, 8); s.text (2, 3, "Wait for Note On", Red); }   // the two "!" sit tight in one cell (photo)
    if (dlRun && dlInfo >= 0) { s.textPx (26, 16, "!!", Red, 8); s.text (2, 3, "Now logging", Red); }   // manual p.6-5: after the first Note On the display says "Now logging" (look guessed like the Wait message)
    drawPerformFooter (s);
    if (dlRun) drawKeys (s, { "---", "---", " Stop", "---", "---" });
    else if (dlSt == 2) drawKeys (s, { " GoOn", " Cancel", " Exec", "---", "---" });
    else if (dlSt == 3) drawKeys (s, { " All", " Sounded", " Cancel", "---", "---" });
    else if (dlSt == 4) drawKeys (s, { " Yes", "---", " No", "---", "---" });
    else drawKeys (s, { dlAll ? "\001AllOff" : "\001AllOn", "---", " Start", "---", "VolInfo" });
}

// Perform EQ: layout read from the S-760 OS v2.24 (record "Perform EQ" at 0x92026): 16 channels in two blocks of 8 ([n] at col 1 / col 21), rows 6,7 9,10 12,13 15,16
// (+3 = screen row), fields H.F H.G L.F L.G at col 4/8/12/16 (+20 in the right block).  The values are placeholders until the number formats are known.
static const int kEqRows[8] = { 9, 10, 12, 13, 15, 16, 18, 19 };
// MIDI implementation, table 2-1: EQ High Frequency (750 Hz - 18 kHz) and Low Frequency (16 - 600 Hz), 25 steps each
static const char* const kEqHfTxt[25] = { "750", "1,0K", "1,3K", "1,5K", "1,8K", "2,0K", "2,3K", "2,5K", "3,0K", "3,5K", "4,0K", "5,0K", "6,0K", "7,0K", "8,0K", "9,0K", "10K", "11K", "12K", "13K", "14K", "15K", "16K", "17K", "18K" };

int Ui::eqFieldAt (int x, int y) const
{
    if (pageId != "PerfEQ" || overlay != Overlay::None || x < 0) return -1;
    const int r = y / kCellH, c = x / kCellW;
    if (r == 21 && c >= 36 && c <= 38) return 64;
    for (int i = 0; i < 8; ++i)
        if (r == kEqRows[i])
            for (int b = 0; b < 2; ++b)
                for (int k = 0; k < 4; ++k) { const int c0 = 4 + 20 * b + 4 * k; if (c >= c0 && c <= c0 + 2) return b * 32 + i * 4 + k; }
    return -1;
}

bool Ui::eqEdit (int id, int dir)
{
    auto cl = [] (int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; };
    if (id == 64) { const int o = eqCh; eqCh = cl (eqCh + dir, 0, 16); return eqCh != o; }
    if (id < 0 || id >= 64) return false;
    const int b = id / 32, i = (id % 32) / 4, k = id % 4;
    int* v = b ? &eqCtl[i][k] : k == 0 ? &eqHf[i] : k == 1 ? &eqHg[i] : k == 2 ? &eqLf[i] : &eqLg[i];
    const int o = *v;
    if (b) *v = cl (*v + dir, 1, 95);                                  // control numbers 1-95 (MIDI implementation)
    else if (k == 0 || k == 2) *v = cl (*v + dir, 0, 24);              // 25 steps (table of the MIDI implementation)
    else *v = cl (*v + dir, -12, 12);                                  // dB
    if (*v != o && ! b && eqStereo)                                    // Stereo: the partner of the pair (1/2, 3/4 ...) gets the same value (guessed)
    {
        int* w = k == 0 ? &eqHf[i ^ 1] : k == 1 ? &eqHg[i ^ 1] : k == 2 ? &eqLf[i ^ 1] : &eqLg[i ^ 1];
        *w = *v;
    }
    return *v != o;
}

void Ui::drawPerformEQ (Screen& s) const
{
    drawPerformHeader (s);
    s.text (7, 1, "Information", Cyan); s.text (7, 14, "[", Cyan); s.text (7, 38, "]", Cyan);
    s.cellFill (8, 1, 19, 1, Yellow); s.cellFill (8, 21, 19, 1, Yellow);                         // attr b1: blue on the yellow bar (reversed: the text takes the colour of the screen)
    s.text (8, 1, "   H.F H.G L.F L.G ", Blue); s.text (8, 21, "   H.F H.G L.F L.G ", Blue);
    const int hov = eqFieldAt (mx, my);
    auto gain = [] (int g) { if (g == 0) return std::string ("0"); const std::string a = std::to_string (std::abs (g)); return std::string (g > 0 ? "+" : "-") + (a.size() < 2 ? " " : "") + a; };
    for (int b = 0; b < 2; ++b)
        for (int i = 0; i < 8; ++i)
        {
            const int r = kEqRows[i], c0 = 1 + 20 * b, n = i + 1;
            s.text (r, c0, "[" + std::to_string (n) + "]", Yellow);                                   // both blocks run [1] - [8] (photo)
            // left: EQ of the part (H.F, H.G, L.F, L.G); right: controller numbers of the four EQ controls
            std::string v[4];
            if (b == 0)
            {
                v[0] = kEqHfTxt[eqHf[i]];
                v[1] = gain (eqHg[i]); v[2] = std::to_string (kEqLfHz[eqLf[i]]); v[3] = gain (eqLg[i]);
            }
            else for (int k = 0; k < 4; ++k) v[k] = std::to_string (eqCtl[i][k]);
            for (int k = 0; k < 4; ++k)
            {
                const bool hv = hov == b * 32 + i * 4 + k;
                const Col fg = hv ? Blue : White;
                if (hv) s.cellFill (r, c0 + 3 + 4 * k, 3, 1, White);                                   // hover: three cells white, text blue
                std::string t = v[k];
                if (b == 0) for (char& ch : t) if (ch >= '0' && ch <= '9') ch = (char) (6 + (ch - '0'));          // left block: the narrow bold digits (codes 6 + digit, as the part numbers of Perform Play) - photo
                if (b == 0 && k == 0 && t.back() == 'K')                                                  // "6,0K": the K is a small K (5 rows high, rows 2-6 of the cell) - drawn pixel by pixel
                {
                    const bool two = t.size() == 3;                                                       // "10K" ... "18K"
                    s.text (r, c0 + 3, t.substr (0, t.size() - 1), fg);
                    const int x = (c0 + (two ? 4 : 5)) * kCellW + 4, y = r * kCellH + 2;
                    s.fill (x, y, 4, 1, fg);     s.fill (x + 8, y, 4, 1, fg);                             // XX..XX
                    s.fill (x, y + 1, 4, 1, fg); s.fill (x + 6, y + 1, 4, 1, fg);                         // XX.XX.
                    s.fill (x, y + 2, 8, 1, fg);                                                          // XXXX..
                    s.fill (x, y + 3, 4, 1, fg); s.fill (x + 6, y + 3, 4, 1, fg);
                    s.fill (x, y + 4, 4, 1, fg); s.fill (x + 8, y + 4, 4, 1, fg);
                    continue;
                }
                s.field (r, c0 + 3 + 4 * k, 3, t, fg, -1, Align::Right);
            }
        }
    s.text (21, 21, "Ctrl Channel", Yellow);
    if (hov == 64) s.cellFill (21, 36, 3, 1, White);
    s.field (21, 36, 3, eqCh == 0 ? "Off" : std::to_string (eqCh), hov == 64 ? Blue : White, -1, Align::Right);
    drawKeys (s, { eqStereo ? "\001Stereo" : "\001Indivi", eqpBypass ? "\001Bypass" : "\001EQ On", "---", "---", "VolInfo" });
}

// ---------------------------------------------------------------------------------------------------- pages read from the S-760 OS v2.24 disk
// Every other page is drawn from its record on the system disk (Tools/s760_os_gen.py -> OsPages.inc): text items (col, row+3 = screen row, colour from the
// attribute: b0 yellow, e0 cyan, f0 white, +1 = reversed bar), frames and the function key labels.  Value fields are not stored in the record (placeholders later).
namespace
{
struct OsItem { int col, row, attr; const char* text; };
struct OsBox { int col, row, w, h; };
struct OsPage { const char* id; const char* title; int off; std::vector<OsItem> items; std::vector<OsBox> boxes; std::vector<std::string> keys; };
const std::vector<OsPage>& osPages()
{
    static const std::vector<OsPage> p = {
#include "OsPages.inc"
    };
    return p;
}
}

void Ui::drawOsPage (Screen& s) const
{
    const OsPage* pg = nullptr;
    for (const auto& q : osPages()) if (pageId == q.id) { pg = &q; break; }
    if (! pg) return;
    const PageDef* d = def();
    bool own = false;                                                // pages with items in rows 1-2 draw their own header lines
    for (const auto& it : pg->items) if (it.row <= 2) own = true;
    if (d->tab == 0 && ! own) drawPerformHeader (s);
    // frames: lines at the cell border (measured on Listen Delete: x = col*16-6 ... (col+w)*16+4, y = (row+3)*8-3 ... (row+3+h)*8+2), gaps under the title texts
    for (const auto& b : pg->boxes)
    {
        const int x0 = b.col * 16 - 6, x1 = (b.col + b.w) * 16 + 4, y0 = (b.row + 3) * 8 - 3, y1 = (b.row + 3 + b.h) * 8 + 2;
        std::vector<std::pair<int, int>> gaps;
        for (const auto& it : pg->items)
            if (it.row == b.row - 1 && it.col >= b.col && it.col < b.col + b.w) gaps.push_back ({ it.col * 16 - 4, (it.col + (int) std::string (it.text).size()) * 16 + 4 });
        int x = x0;
        for (const auto& g : gaps) { if (g.first > x) s.fill (x, y0, g.first - x, 1, Cyan); x = std::max (x, g.second); }
        if (x1 + 2 > x) s.fill (x, y0, x1 + 2 - x, 1, Cyan);
        s.fill (x0, y1, x1 - x0 + 2, 1, Cyan);
        s.fill (x0, y0, 2, y1 - y0 + 1, Cyan); s.fill (x1, y0, 2, y1 - y0 + 1, Cyan);
    }
    for (const auto& it : pg->items)
    {
        const int hi = it.attr & 0xf0, bar = it.attr & 1;
        if ((it.attr & 0x0e) != 0 || (hi != 0xb0 && hi != 0xe0 && hi != 0xf0)) continue;      // low attributes = templates of the dynamic disk header
        const std::string t = it.text;
        bool glyph = false; for (unsigned char c : t) if (c >= 0x7f) glyph = true;
        if (glyph && ! isEnvPage()) continue;
        const bool lp = isEnvPage() || pageId == "PartialCommon" || pageId == "PartialLFO";
        if (! lp && hi == 0xe0 && t.size() > 2 && t[0] == '[' && (t.find (',') != std::string::npos || t.find (':') != std::string::npos)) continue;
        if (! lp && hi == 0xe0 && t.size() > 2 && t.back() == ']' && t.find (',') != std::string::npos) continue;   // second line of such a help text ("Mod,Ctrl]"): drawn with it by the page   // value lists: help text of the selected field
        if (pageId == "Sampling" && sampSt != SampSt::Idle && it.row >= 2) continue;          // armed / sampling: the parameters are hidden
        if (pageId == "LoopSmooth") continue;                                                 // drawn by drawQsLoop
        if (pageId == "LoopSmooth" && it.col >= 32 && it.row >= 14) continue;                // right panel is drawn by drawSampleExtras
        const Col col = hi == 0xb0 ? Yellow : hi == 0xe0 ? Cyan : White;
        if (bar) { s.cellFill (it.row + 3, it.col, (int) t.size(), 1, col); s.text (it.row + 3, it.col, t, col == White ? Black : Blue); }
        else if (lp && hi == 0xe0) s.textPx (it.col * kCellW, (it.row + 3) * kCellH, t, col, kCellW);      // help lists: every character incl. the commas takes a cell
        else s.text (it.row + 3, it.col, t, col);
    }
    std::vector<std::string> keys;
    for (int k = 0; k < 5 && k < (int) pg->keys.size(); ++k)
    {
        std::string l = pg->keys[(size_t) k];
        const size_t a = l.find_first_not_of (' '), b = l.find_last_not_of (' ');
        if (a != std::string::npos && l.substr (a, b - a + 1) == "---") l = "---";
        keys.push_back (l);
    }
    if (isPartPage() && ! keys.empty()) keys[0] = partGlobal ? "\001Global" : "\001Single";
    if (pageId == "SysVolID" && ! keys.empty()) keys[0] = sys.vidMark == 31 ? "\001AllOff" : "\001AllOn";
    if (pageId == "PartialSMT" && keys.size() > 1) keys[1] = smtStereo ? "\001Stereo" : "\001Mono";
    if (pageId == "LoopSmooth" && ! qsLoop)                                                              // photo (empty slot): three teal "---", Recover, Exec; with a sample: edit mode, key on mode, loop lock (manual p.3-49)
    {
        static const char* ko[5] = { "\001KeyStr", "\001KeyLp", "\001KeyEnd", "\001KeyR-L", "\001KeyR-E" };
        if (loopSample() < 0) keys = { "---", "---", "---", "Recover", "Exec" };
        else if (lsWide) keys = { qlStereo ? "\001Stereo" : "Mono", ko[qlKeyOn], qlLock ? "\001L.Lock" : "\001L.Unlk", "---", "Param" };
        else keys = { qlStereo ? "\001Stereo" : "Mono", ko[qlKeyOn], qlLock ? "\001L.Lock" : "\001L.Unlk", "Recover", "Exec" };
    }
    if (pageId == "Truncate" || pageId == "AreaErase" || pageId == "CutSplice" || pageId == "BitConvert" || pageId == "RateConvert" || pageId == "CompExpand" || pageId == "DigitalFilter")
        keys = { pageId == "RateConvert" && loopSample() >= 0 ? "Correct" : "---", "---", "---", "Recover", "Exec" };
    if (pageId == "Combine" || pageId == "Mixing" || pageId == "Insert") keys = { "---", "\001KeyStr", "---", "Recover", "Exec" };
    if (pageId == "Combine" && ! tsSearch && loopSample() >= 0) keys = { "---", "\001KeyFrm", "---", "Recover", "Exec" };                  // photo 89dc47c5 (other modes unknown)
    if ((pageId == "Insert" || pageId == "Mixing") && ! tsSearch && loopSample() >= 0) { static const char* ik[6] = { "\001KeyStr", "\001KeyLp", "\001KeyR-L", "\001KeyR-E", "\001KeyF-T", "\001KeyTo" }; static const char* ik2[2] = { "\001KeyFT1", "\001KeyFT2" }; (void) ik; keys = { "---", inKey >= 4 ? ik2[inKey - 4] : ik[inKey], "---", "Recover", "Exec" }; }
    if (pageId == "AreaErase" && ! tsSearch && loopSample() >= 0)
    {
        static const char* ck[6] = { "\001KeyStr", "\001KeyLp", "\001KeyR-L", "\001KeyR-E", "\001KeyF-T", "\001KeyTo" };
        keys = trSearch ? std::vector<std::string> { "---", ck[csKey], "---", "---", "Param" } : std::vector<std::string> { "---", ck[csKey], "---", "Recover", "Exec" };
    }
    if (pageId == "Truncate" && ! tsSearch && loopSample() >= 0) keys = trSearch ? std::vector<std::string> { "---", "\001KeyStr", "---", "---", "Param" } : std::vector<std::string> { "---", "\001KeyStr", "---", "Recover", "Exec" };
    if (pageId == "CutSplice" && ! tsSearch && loopSample() >= 0)
    {
        static const char* ck[6] = { "\001KeyStr", "\001KeyLp", "\001KeyR-L", "\001KeyR-E", "\001KeyF-T", "\001KeyTo" };                // manual p.3-56 order
        keys = csSearch ? std::vector<std::string> { "---", ck[csKey], "---", "---", "Param" } : std::vector<std::string> { "---", ck[csKey], "---", "Recover", "Exec" };
    }
    if (pageId == "BitConvert" && ! tsSearch && loopSample() >= 0) keys = bcSearch ? std::vector<std::string> { "---", "\001KeyStr", "---", "---", "Param" } : std::vector<std::string> { "---", "\001KeyStr", "---", "Recover", "Exec" };
    if (tsLike() && tsSearch) keys = std::vector<std::string> { "---", "\001KeyStr", "---", "---", "Param" };     // W.Graph view of every wave page (Rule 5)
    else if (pageId == "TimeStretch") keys = std::vector<std::string> { tsAuto ? "---" : "Search", loopSample() >= 0 ? "\001KeyStr" : "---", "---", "Recover", "Exec" };
    if (pageId == "AutoTrunNorm") keys = { atnAll ? "\001AllOff" : "\001AllOn", "---", "---", "---", "Exec" };                         // photo (no sample selected): three teal "---", Recover, Exec
    if (pageId == "LoopSmooth" && qsLoop)
    {
        static const char* ko[5] = { "\001KeyStr", "\001KeyLp", "\001KeyEnd", "\001KeyR-L", "\001KeyR-E" };
        keys = { "Trun", ko[qlKeyOn], qlLock ? "\001L.Lock" : "\001L.Unlk", "---", "Exit" };
    }
    if (pageId == "Sampling")
    {
        const std::string mon = smpMon ? "\001MonOff" : "\001MonOn";
        if (sampSt == SampSt::Idle) keys = { "New", mon, "Ready", "---", quickSamp ? "Exit" : "---" };
        else if (sampSt == SampSt::Armed) keys = { "Start", mon, "Cancel", "---", "---" };
        else if (sampSt == SampSt::Working) keys = { "\002---", "\002---", rec->state() == Recorder::Rec ? "\002---" : "Cancel", "---", "---" };
        else keys = { "\001Point", "Retry", "Next", "Loop", "End" };                         // photo 17.12. 16:47: □Point also without marks (then no effect, manual Adv. 3-47)
    }
    if (! keyOnList().empty() && keys.size() > 1 && keys[1].rfind ("\001Key", 0) == 0) keys[1] = "\001" + keyOnList()[(size_t) std::min (pkIdx, (int) keyOnList().size() - 1)];   // F2 Key On Mode (manual)
    if (isEnvPage()) drawEnvPage (s);
    else if (pageId == "PartialCommon") drawPartCommon (s);
    else if (pageId == "PartialLFO") drawPartLfo (s);
    else if (pageId == "PartialSMT") drawPartSmt (s);
    if (! isPatchPage()) drawKeys (s, keys);                // Patch Common has no key row
    drawSampleExtras (s);
}

// Window rule (like Select Sample on the 550): all text cells that touch a window or its shadow (+8 right, +4 below) are blanked completely
static void blankCells (Screen& s, int x, int y, int w, int h)
{
    const int c0 = x / kCellW, c1 = (x + w + 8 - 1) / kCellW, r0 = y / kCellH, r1 = (y + h + 4 - 1) / kCellH;
    s.cellFill (r0, c0, c1 - c0 + 1, r1 - r0 + 1, Blue);
}

// ---------------------------------------------------------------------------------------------------- Disk Save
// Flow measured on 15 screenshots of a real S-760 saving to floppy: Save -> Confirmation (counts, disks needed) -> [caution: system disk] -> [not formatted: format?]
// -> "Now Formatting" -> "Now Working" (log of the files written, counter = blocks still to write) -> "Please Change Disk" ... -> back to the page.
// The floppy is the disk image of the host: every disk of the set is handed over with onSaveImage; edits of the partials are written into the image.
static std::string svHead (const std::string& t) { std::string r = t + " "; while (r.size() < 25) r += '.'; return r; }

void Ui::svRects (int r[2][4]) const
{
    int top = 132; bool b = false;
    if (svSt == SvSt::Caution) { top = 124; b = true; }
    else if (svSt == SvSt::DataDisk) { top = 132; b = true; }
    else if (svSt == SvSt::NotFmt) top = 116;
    else if (svSt == SvSt::ChangeDisk) { top = 116; b = true; }
    else if (svSt == SvSt::NameAsk) top = 125;
    else if (svSt == SvSt::CantExec) { r[0][0] = 266; r[0][1] = 126; r[0][2] = 75; r[0][3] = 14; r[1][0] = r[1][1] = -1000; r[1][2] = r[1][3] = 1; return; }          // photo d7b28a8f: single OK button
    const int yx = b ? 218 : 203, nx = b ? 331 : 315;
    r[0][0] = yx; r[0][1] = top; r[0][2] = 91; r[0][3] = 14;
    r[1][0] = nx; r[1][1] = top; r[1][2] = 75; r[1][3] = 14;
}

int Ui::svButton (int x, int y) const
{
    if (! svDialog()) return 0;
    int r[2][4]; svRects (r);
    for (int i = 0; i < 2; ++i) if (x >= r[i][0] && x < r[i][0] + r[i][2] && y >= r[i][1] && y < r[i][1] + r[i][3]) return i + 1;
    return 0;
}

void Ui::svBuildScript (int d)
{
    svScript.clear();
    if (! floppy.ok || floppy.volumes.empty()) return;
    const auto& v = floppy.volumes[0];
    int last = -1;
    auto diskOf = [&] (int i) { return std::min (svDisks - 1, smpDisk (v.samples[(size_t) i])); };    // record +0x29 (item 59)
    for (int i = 0; i < (int) v.samples.size(); ++i) if (diskOf (i) <= d) last = i;
    for (int i = 0; i <= last; ++i) svScript.push_back ({ 1, v.samples[(size_t) i].name, diskOf (i) == d ? v.samples[(size_t) i].blocks : 0 });
    if (d == svDisks - 1)
    {
        svScript.push_back ({ 0, svHead ("# Partial File"), 0 });
        for (const auto& p : v.partials) svScript.push_back ({ 1, p.name, 0 });
        svScript.push_back ({ 0, svHead ("# Patch File"), 0 });
        for (const auto& n : v.patchNames) svScript.push_back ({ 1, n, 0 });
        svScript.push_back ({ 0, svHead ("# Performance File"), 0 });
        for (const auto& n : v.perfNames) svScript.push_back ({ 1, n, 0 });
        svScript.push_back ({ 0, svHead ("# Volume File"), 0 });
        svScript.push_back ({ 1, v.id + ":" + v.name, 0 });
        if (svDisks > 1) svScript.push_back ({ 0, svHead ("# Disk Number Setting"), 0 });         // photo 18.12. 13:44: then "Please, Disk No. 1"
    }
}

void Ui::svStartPass()
{
    svLog.clear();
    svLog.push_back ({ 0, svHead ("# File Scanning") }); svLog.push_back ({ 0, svHead ("# Sample File") });
    svBuildScript (svDisk);
    svNext = 0; svMs = 0; svFmt = 0;
    int before = 0;                                                  // blocks on the disks already written
    if (floppy.ok && ! floppy.volumes.empty())
        for (const auto& sm : floppy.volumes[0].samples) if (std::min (svDisks - 1, smpDisk (sm)) < svDisk) before += sm.blocks;
    svCount = std::max (0, svTotal - before);
    std::string lab; for (char c : floppy.label) lab += (char) std::tolower ((unsigned char) c);
    if (svDisk == 0 && lab.find ("system") != std::string::npos) svSt = SvSt::Caution;
    else if (svDisk == 0 && svFormatted && floppy.ok && ! floppy.volumes.empty()) svSt = SvSt::DataDisk;      // the disk already holds sound data
    else if (svDisk > 0 && svFormatted) svSt = SvSt::DataDisk;                                               // photo 18.12. 13:43: disk 2 of the set holds sound data -> CAUTION as on disk 1
    else if (! svFormatted) svSt = SvSt::NotFmt;
    else svSt = SvSt::Working;
}

void Ui::svSaveImage (int disk)
{
    const auto it = diskImgs.find (disk);
    if (it == diskImgs.end() || ! floppy.ok || floppy.volumes.empty()) { imgMsg = "Disk " + std::to_string (disk + 1) + " of the set is not loaded: not saved"; imgMsgErr = true; return; }
    std::vector<uint8_t> b = it->second.second;
    { DiskVolume t = memLoaded ? memVol : floppy.volumes[0]; t.partials.resize (floppy.volumes[0].partials.size()); patchPartials (t, b); patchCommon (t, b, floppy.volumes[0].patchInfo.size()); }    // edits of the memory go back into the image (first volume's partials)
    std::string n = it->second.first; const auto dot = n.rfind ('.'); if (dot != std::string::npos) n.erase (dot);
    if (onSaveImage) onSaveImage (n, b);
    imgMsg = "Saved disk " + std::to_string (disk + 1) + "  " + n; imgMsgErr = false;
}

bool Ui::svClick (int x, int y, int dir)
{
    if (akSt != 0) return akLdClick (x, y, dir);
    if (ldSt != LdSt::Idle) return ldClick (x, y, dir);
    if (svSt == SvSt::Scan) { if (dir > 0) svSt = SvSt::Idle; return true; }          // photos: scanning the files, the right button (EXIT) cancels
    if (svSt == SvSt::PleaseDisk1) { if (dir <= 0) svSt = SvSt::Idle; return true; }   // status "Cancel/-" (photo 18.12. 13:44)
    if (svSt == SvSt::SameName)                                                         // manual Basic p.8-12: Yes overwrite, No only other names, Cancel
    {
        const int b = dir > 0 ? 0 : svSnButton (x, y);
        if (b == 3) svSt = SvSt::Idle; else if (b == 1 || b == 2) { svSt = SvSt::Idle; svHdRun (b == 1 ? 0 : 1); }
        return true;
    }
    if (! svDialog()) return false;                                  // formatting / working: no input
    if (svSt == SvSt::CantExec) { if (dir <= 0 && svButton (x, y) == 1) { svSt = SvSt::Idle; if (dfSt == 4) { dfSt = 2; dfMs = 0; } } return true; }       // OK
    if (svSt == SvSt::NameAsk)                                       // Sampling, Ready without a name
    {
        const int nb = dir > 0 ? 0 : svButton (x, y);
        if (nb == 1) { svSt = SvSt::Idle; sampName = "NEW:Unnamed"; if (smpArm()) sampSt = SampSt::Armed; }
        else if (nb == 2) { svSt = SvSt::Idle; ascii = true; asciiBuf = "NEW:Unnamed"; asciiOw = true; asciiCur = 11; }          // No: the ASCII keyboard asks for a name
        return true;
    }
    const int b = dir > 0 ? 0 : svButton (x, y);
    if (b == 0) return false;
    if (b == 2) { svSt = SvSt::Idle; return true; }                  // No: cancel
    switch (svSt)
    {
        case SvSt::Confirm:
        {
            svTotal = 0; svDisks = 1;
            for (size_t i = 0; i < floppy.volumes.size() && i < 16; ++i) if ((saveMarks >> i) & 1u) svTotal += (int) (floppy.volumes[i].mem.size() / kBlockWords);
            svDisks = std::max (1, (svTotal + perDisk() - 1) / perDisk());
            if (floppy.ok && ! floppy.volumes.empty())                                    // the disks of the set as the sample records say (item 59: S-760 disks start at block 5)
                for (const auto& sm : floppy.volumes[0].samples) if (sm.raw.size() >= 0x30) svDisks = std::max (svDisks, smpDisk (sm) + (sm.raw[0x28] + std::max (1, sm.blocks) - 1) / perDisk() + 1);
            svDisk = 0; svFormatted = floppy.ok;
            svStartPass();
            break;
        }
        case SvSt::Caution: case SvSt::DataDisk: svSt = svFormatted ? SvSt::Working : SvSt::NotFmt; break;
        case SvSt::NotFmt: svSt = SvSt::Formatting; svFmt = 0; svMs = 0; break;
        case SvSt::ChangeDisk: svSaveImage (svDisk); ++svDisk; svFormatted = diskImgs.count (svDisk) > 0; svStartPass(); break;   // a loaded image of that disk of the set: formatted, with sound data
        default: break;
    }
    return true;
}

bool Ui::tick (int ms)
{
    const bool a = smpPoll();
    const bool b = tickMain (ms);
    return a || b;
}

bool Ui::tickMain (int ms)
{
    if (plMode != 0)                                                                                  // play display: the position runs while the mouse button is held, at the speed of the sound (sample rate x percent)
    {
        const int q = plZone == 15 && plSmp >= 0 ? plSmp : loopSample();
        if (q < 0) plStop();
        else
        {
            const long words = std::max (1L, mem().samples[(size_t) q].words);
            static const double kHz[8] = { 48000, 44100, 24000, 22050, 30000, 15000, 32000, 16000 };            // same speed as the sound: sample rate x percent (user 10.12. 12:58: the cursor must run with the sound)
            plPos += (double) plDir * kHz[mem().samples[(size_t) q].fcode & 7] * (double) plPct / 100.0 * (double) ms / 1000.0;
            (void) words;
            if (plPos >= (double) plB) { if (plWrap && plB > plA) plPos = (double) plA + (plPos - (double) plB); else { plPos = (double) plB; plMode = 0; } }          // end of the range: playback ends (KeyLp / KeyR-L: starts again)
            else if (plPos <= (double) plA) { if (plWrap && plB > plA) plPos = (double) plB - ((double) plA - plPos); else { plPos = (double) plA; plMode = 0; } }
            qlTime = (long) plPos;                                                                     // the red line (Current Point) runs along and stays where the playback ended
        }
        return true;
    }
    if (sysDump) return sysDumpTick (ms);
    if (dfSt == 1) { dfMs += ms; if (dfMs >= 1000) { dfMs = 0; if (dfOvf) { dfSt = 4; dlgHead = "Attention !"; dlgHeadCol = 15; tsMsg = " LEVEL OVERFLOW"; svSt = SvSt::CantExec; } else dfSt = 2; } return true; }
    if (dfSt == 2) { dfMs += ms; if (dfMs >= 1200) { const int q = loopSample(); if (q >= 0 && dfOut.size() == mem().samples[(size_t) q].pcm.size()) { recSave (q); mem().samples[(size_t) q].pcm = dfOut; } dfSt = 3; dfMs = 0; } return true; }
    if (dfSt == 3) { dfMs += ms; if (dfMs >= 1500) { dfSt = 0; dfMs = 0; } return true; }
    if (tsSt == 1) { tsMs += ms; if (tsMs >= 1200) { tsRun(); tsSt = 2; tsMs = 0; } return true; }
    if (tsSt == 2) { tsMs += ms; if (tsMs >= 1500) { tsSt = 0; tsMs = 0; } return true; }
    if (opSt == 1) { opMs += ms; if (opMs >= 900) { opMs = 0; opSt = opFinish() ? 2 : 0; } return true; }
    if (opSt == 2) { opMs += ms; if (opMs >= 1500) { opSt = 0; opMs = 0; } return true; }
    if (atnSt == 1) { atnMs += ms; if (atnMs >= 1200) { atnSt = 2; atnMs = 0; } return true; }                   // Auto Trun/Norm: simulated run (GUESS 1.2 s)
    if (! vdMsg.empty()) { vdMs += ms; if (vdMs >= 1500) { vdMsg.clear(); return true; } }
    if (overlay == Overlay::Cmd && cmdKind == 3 && ! cmdMsg.empty()) { cmdMs += ms; if (cmdMs >= 1500) { cmdMsg.clear(); return true; } }   // "!!Complete" goes away (photo 16:50 no longer shows it; 1.5 s GUESS like Volume Dump)
    if (imgMsgErr && ! imgMsg.empty()) { imgMsgMs += ms; if (imgMsgMs >= 3000) { imgMsg.clear(); imgMsgErr = false; imgMsgMs = 0; return true; } }   // red "No volume on this disk" etc. no longer stays (user 18.12. 17:16; 3 s GUESS)
    if (! ldsvMsg.empty()) { ldsvMs += ms; if (ldsvMs >= 1500) { ldsvMsg.clear(); return true; } }
    if (! qlMsg.empty()) { qlMsgMs += ms; if (qlMsgMs >= 1500) { qlMsg.clear(); return true; } }
    if (wvDone) { wvDoneMs += ms; if (wvDoneMs >= 1500) { wvDone = false; return true; } }          // "!!Complete" goes away (1.5 s GUESS like Copy / Delete)
    if (dlSt == 5) { dlDoneMs += ms; if (dlDoneMs >= 1500) { dlSt = 0; return true; } }                         // "Complete" disappears (GUESS 1.5 s)
    if (dlRun && pageId == "ListenDelete")
    {
        for (int p = 0; p < playCount() && p < 16; ++p)                                                           // keys held on the screen keyboard / MIDI (catches what the MIDI hook did not)
        {
            const int c0 = playChan (p) - 1;
            if (heldNote >= 0 && c0 == kbCh()) dlLogNote (c0, heldNote);
            if (heldExt) for (int nn = 21; nn <= 108; ++nn) if (heldExt (c0, nn)) dlLogNote (c0, nn);
        }
        bool ch = dlPoll();
        dlMs += ms; if (dlMs >= 500) { dlMs %= 500; dlBlink = ! dlBlink; ch = true; }
        if (ch) return true;
    }
    if (akSt != 0) return akTick (ms);
    if (ldSt != LdSt::Idle) return ldTick (ms);
    if (svSt == SvSt::Scan) { svMs += ms; if (svMs < (svHd ? 0 : 1200)) return false; svMs = 0; svSt = SvSt::Confirm; return true; }
    if (svSt == SvSt::Formatting)
    {
        svMs += ms;
        const int steps = svMs / 30; svMs %= 30;
        if (steps == 0) return false;
        svFmt = std::min (79, svFmt + steps * 3);
        if (svFmt >= 79) { svFormatted = true; svSt = SvSt::Working; svMs = 0; }
        return true;
    }
    if (svSt == SvSt::PleaseDisk1)                                                                  // disk 1 again: as Disk Load "Please, Disk No." - the loaded image of disk 1 counts as inserted
    {
        svMs += ms;
        if (diskImgs.find (0) == diskImgs.end()) { if (svMs >= 600 && ! svAsked) { svAsked = true; if (onOpenImage) onOpenImage(); } return false; }
        if (svMs < 900) return false;
        svSaveImage (0); svSt = SvSt::Idle; svMs = 0;
        return true;
    }
    if (svSt != SvSt::Working) return false;
    svMs += ms;
    if (svNext >= (int) svScript.size())
    {
        if (! svHd && svMs < 400) return false;
        if (svHd) { svHd = false; svSt = SvSt::Idle; svMs = 0; return true; }                    // hard disk: already written
        if (svDisk < svDisks - 1) { svSt = SvSt::ChangeDisk; svMs = 0; return true; }
        svSaveImage (svDisk); svMs = 0; svAsked = false;
        svSt = svDisks > 1 ? SvSt::PleaseDisk1 : SvSt::Idle;                                        // photo 18.12. 13:44: "Please, Disk No. 1" for the disk number setting
        return true;
    }
    const auto& ev = svScript[(size_t) svNext];
    const int wait = ev.kind == 0 ? 300 : 120 + ev.blocks * 6;
    if (svMs < (svHd ? 3000 / std::max (1, (int) svScript.size()) : wait)) return false;   // hard disk: the whole save takes about 3 s (user 18.12. 17:25)
    svMs = 0; ++svNext;
    svLog.push_back ({ ev.kind, ev.text }); svCount = std::max (0, svCount - ev.blocks);
    return true;
}



// ---------------------------------------------------------------------------------------------------- Disk Save onto a hard disk image (18.12.)
// The writing follows the model measured on a real S-760 (RolandHd::save, Docs/HD_Schreibformat.md). The image is written directly (user 16.12.: no backup);
// "Same Name Found" asks when the Overwrite Switch is Off (manual Basic p.8-12).
bool Ui::hdSaveMode() const
{
    if (pageId != "DiskSave" || diskCd < 0 || diskCd > 6) return false;
    if (onCd && onCd().id == diskCd) return false;
    return rolandAt (diskCd) != nullptr;
}

std::vector<std::pair<std::string, double>> Ui::svHdList() const
{
    std::vector<std::pair<std::string, double>> l;
    if (! (memLoaded || (floppy.ok && ! floppy.volumes.empty()))) return l;
    const auto& v = mem();
    auto secOf = [&] (const std::vector<int>& smps) { std::vector<int> u = smps; std::sort (u.begin(), u.end()); u.erase (std::unique (u.begin(), u.end()), u.end()); double t = 0; for (int x : u) if (x >= 0 && x < (int) v.samples.size()) t += v.samples[(size_t) x].sec; return t; };
    auto smpOfPart = [&] (int x) { std::vector<int> r; if (x >= 0 && x < (int) v.partials.size()) for (int k = 0; k < 4; ++k) if (v.partials[(size_t) x].smp[k] >= 0) r.push_back (v.partials[(size_t) x].smp[k]); return r; };
    auto smpOfPatch = [&] (int p) { std::vector<int> r; if (p >= 0 && p < (int) v.patchKey.size()) for (int k = 0; k < 88; ++k) for (int s : smpOfPart (v.patchKey[(size_t) p][(size_t) k])) r.push_back (s); return r; };
    auto smpOfPerf = [&] (int f) { std::vector<int> r; if (f >= 0 && f < (int) v.perfMaps.size()) for (int q = 0; q < 16; ++q) for (int s : smpOfPatch (v.perfMaps[(size_t) f].patch[q])) r.push_back (s); return r; };
    auto withId = [&] (std::string n) { if (! svId.empty()) for (size_t k = 0; k < 3 && k < svId.size() && k < n.size(); ++k) n[k] = svId[k]; return n; };
    if (svTg == 0) { std::vector<int> all; for (int f = 0; f < (int) v.perfMaps.size(); ++f) for (int s : smpOfPerf (f)) all.push_back (s); l.push_back ({ withId (v.id + ":" + v.name), secOf (all) }); }
    if (svTg == 1) for (int f = 0; f < (int) v.perfMaps.size(); ++f) l.push_back ({ withId (f < (int) v.perfNames.size() ? v.perfNames[(size_t) f] : std::string ("NEW:Unnamed")), secOf (smpOfPerf (f)) });
    if (svTg == 2) for (int p = 0; p < (int) v.patchKey.size(); ++p) l.push_back ({ withId (p < (int) v.patchNames.size() ? v.patchNames[(size_t) p] : std::string ("NEW:Unnamed")), secOf (smpOfPatch (p)) });
    if (svTg == 3) for (int x = 0; x < (int) v.partials.size(); ++x) l.push_back ({ withId (v.partials[(size_t) x].name), secOf (smpOfPart (x)) });
    if (svTg == 4) for (int x = 0; x < (int) v.samples.size(); ++x) l.push_back ({ withId (v.samples[(size_t) x].name), v.samples[(size_t) x].sec });
    return l;
}

RolandHd::SaveReq Ui::svHdReq() const
{
    RolandHd::SaveReq rq; rq.target = svTg; rq.id = svId;
    for (int i = 0; i < (int) svHdMark.size(); ++i) if (svHdMark[(size_t) i]) rq.items.push_back (i);
    return rq;
}

int Ui::svSnButton (int x, int y) const
{
    if (svSt != SvSt::SameName || y < 134 || y >= 148) return 0;
    static const int bx[3][2] = { { 154, 92 }, { 266, 76 }, { 362, 108 } };
    for (int b = 0; b < 3; ++b) if (x >= bx[b][0] && x < bx[b][0] + bx[b][1]) return b + 1;
    return 0;
}

bool Ui::svHdRun (int sameName)
{
    const RolandHd* hd = rolandAt (diskCd);
    if (! hd) return false;
    const int id = diskCd;
    RolandHd::SaveReq rq = svHdReq(); rq.sameName = sameName;
    RolandHd::SaveResult res;
    auto w = [this, id] (uint64_t off, const uint8_t* p, size_t n) { return onHdWrite && onHdWrite (id, off, p, n); };
    const bool ok = onHdWrite && hd->save (mem(), rq, w, res);
    rhdKey.erase (id);                                                                             // the image changed: read it again
    if (! ok) { dlgHead = "Can't Execute."; dlgHeadCol = 13; tsMsg = res.error.empty() ? std::string (" HD Write Error") : " " + res.error; svSt = SvSt::CantExec; return false; }
    // the log of what was written ("!!Now Working", the names run through as on the floppy; photo 14:40:07)
    svLog.clear(); svScript.clear();
    svLog.push_back ({ 0, svHead ("# File Scanning") });
    static const char* const head[5] = { "# Volume File", "# Performance File", "# Patch File", "# Partial File", "# Sample File" };
    for (int t : { 4, 3, 2, 1, 0 })
    {
        if (res.names[t].empty()) continue;
        svScript.push_back ({ 0, svHead (head[t]), 0 });
        for (const auto& n : res.names[t]) svScript.push_back ({ 1, n, 0 });
    }
    const auto list = svHdList();
    svHdName = svTg == 0 ? (list.empty() ? std::string() : list[0].first) : (! res.names[svTg].empty() ? res.names[svTg][0] : std::string());
    svHd = true; svNext = 0; svMs = 0; svSt = SvSt::Working;
    for (auto& m : svHdMark) m = 0;
    return true;
}

// ---------------------------------------------------------------------------------------------------- Disk Load
int Ui::ldButton (int x, int y) const
{
    static const int bx[3] = { 171, 283, 379 }, bw[3] = { 90, 75, 106 };
    if (y < 116 || y >= 130) return 0;
    for (int i = 0; i < 3; ++i) if (x >= bx[i] && x < bx[i] + bw[i]) return i + 1;
    return 0;
}

int Ui::ldSameNames() const
{
    int n = 0;
    const auto src = markedSrc(); const int tg = std::max (0, std::min (7, tgSel));
    if (ldHd >= 0)
    {
        if (const RolandHd* h = rolandAt (ldHd))
        {
            if (tg > 0) { DiskVolume v; h->loadItems (tg, src, v, false); n += sameNameCount (memVol, v); }
            else for (int i : src) { DiskVolume v; h->loadVolume (i, v, false); n += sameNameCount (memVol, v); }
        }
        return n;
    }
    if (tg > 0) { if (! floppy.volumes.empty()) n += sameNameCount (memVol, pickItems (floppy.volumes[0], tg, src)); return n; }
    for (int i : src) if (i >= 0 && i < (int) floppy.volumes.size()) n += sameNameCount (memVol, floppy.volumes[(size_t) i]);
    return n;
}

void Ui::ldStart (bool clear)
{
    ldClear = clear;
    if (clear) ldIntSec = 363.8;
    ldVols.clear(); ldScript.clear(); ldLog.clear(); ldHdVols.clear();
    const RolandHd* hd = ldHd >= 0 ? rolandAt (ldHd) : nullptr;
    if (ldHd >= 0 && ! hd) { ldSt = LdSt::Idle; return; }
    ldTg = std::max (0, std::min (7, tgSel)); ldItems = markedSrc();                 // Target (manual Advanced p.3-70, item 59)
    std::string firstItem;
    if (ldTg > 0 && ! ldItems.empty())
    {
        if (hd) { const auto& il = hd->items (ldTg); if (ldItems[0] >= 0 && ldItems[0] < (int) il.size()) firstItem = il[(size_t) ldItems[0]].first; ldVols.push_back (0); ldHdVols.emplace_back(); hd->loadItems (ldTg, ldItems, ldHdVols.back()); }
        else if (! floppy.volumes.empty()) { const auto il = itemList (floppy.volumes[0], ldTg); if (ldItems[0] >= 0 && ldItems[0] < (int) il.size()) firstItem = il[(size_t) ldItems[0]].first; ldVols.push_back (0); ldHdVols.push_back (pickItems (floppy.volumes[0], ldTg, ldItems)); }
    }
    else if (hd) for (int i : ldItems) { if (i < 0 || i >= (int) hd->vols.size()) continue; ldVols.push_back ((int) ldHdVols.size()); ldHdVols.emplace_back(); hd->loadVolume (i, ldHdVols.back()); }   // the waves are read now (a few MB per volume)
    else for (int i : ldItems) if (i >= 0 && i < (int) floppy.volumes.size() && ! floppy.volumes[(size_t) i].noVol) ldVols.push_back (i);
    if (ldVols.empty()) { ldSt = LdSt::Idle; return; }
    const std::vector<DiskVolume>& srcV = hd || ldTg > 0 ? ldHdVols : floppy.volumes;
    ldFile = 1; ldNext = 0; ldMs = 0; ldCount = 0; ldDiskNo = 0;
    const auto& v0 = srcV[(size_t) ldVols[0]];
    ldVol = ldTg > 0 ? firstItem : v0.id + ":" + v0.name;
    int cur = -1;
    for (int vi : ldVols)
        for (size_t si = 0; si < srcV[(size_t) vi].samples.size(); ++si)
        {
            const auto& sm = srcV[(size_t) vi].samples[si];
            if (! clear && ldPolicy == 2) { bool same = false; for (const auto& o : memVol.samples) if (o.name == sm.name) same = true; if (same) continue; }          // "No": identical names are not loaded
            const int d = hd ? 0 : smpDisk (sm);                                        // disk of the set from the sample record (+0x29; item 59)
            if (d != cur) { ldScript.push_back ({ d, "", 0, 0.0 }); cur = d; }
            ldScript.push_back ({ d, sm.name, sm.blocks, sm.sec, vi, (int) si });
            if (! hd && sm.raw.size() >= 0x30)                                            // the sample goes on on the next disk (measured L701 / L707): that disk is asked for too
            { const int e = d + (sm.raw[0x28] + std::max (1, sm.blocks) - 1) / perDisk(); if (e != cur) { ldScript.push_back ({ e, "", 0, 0.0 }); cur = e; } }
        }
    ldFull = false; ldSkipped.clear();
    ldLog.push_back (svHead ("# File Scanning")); ldLog.push_back (svHead ("# Sample File"));
    ldLog.push_back ("#  <[EXIT] for Cancel>");
    ldSt = LdSt::Scan;
}

bool Ui::ldClick (int x, int y, int dir)
{
    if (ldSt == LdSt::Confirm)
    {
        const int b = dir > 0 ? 0 : ldButton (x, y);
        if (b == 0) return false;
        if (b == 3) ldSt = LdSt::Idle;
        else if (b == 2 && memLoaded && sys.overwrite == 0 && ldSameNames() > 0) ldSt = LdSt::SameName;           // Overwrite Switch Off: "Same Name! Overwrite?"
        else { ldPolicy = b == 2 ? 1 : 0; if (b == 2 && memLoaded && ldSameNames() == 0) ldPolicy = 0; ldStart (b == 1); }
        return true;
    }
    if (ldSt == LdSt::SameName)
    {
        const int b = dir > 0 ? 0 : ldButton (x, y);
        if (b == 0) return false;
        if (b == 3) ldSt = LdSt::Idle; else { ldPolicy = b == 1 ? 1 : 2; ldStart (false); }          // F1 Yes: overwrite, F2 No: only the differently named sounds
        return true;
    }
    if (ldSt == LdSt::Please && dir <= 0) { ldSt = LdSt::Idle; return true; }          // Cancel
    if (ldSt == LdSt::Scan && dir > 0) { ldSt = LdSt::Idle; return true; }            // [EXIT] for Cancel
    return false;
}

// System SCSI "Initial Drive" / "Initial Volume" (manual Adv. 3-94): at start the volume with PG# 64+n is loaded from that drive.
// The PG# of the volumes is not in our data - GUESS: PG# 65 = the first volume of the drive, 66 the second ...  Only Roland HD / CD images (SCSI 0-6).
bool Ui::initialLoad()
{
    if (sys.initVol <= 0 || sys.initDrive < 0 || sys.initDrive > 6 || ldSt != LdSt::Idle) return false;
    const RolandHd* h = rolandAt (sys.initDrive);
    if (! h || sys.initVol > (int) h->vols.size()) return false;
    setPage ("DiskLoad"); diskCd = sys.initDrive; ldHd = sys.initDrive;
    tgSel = 0; diskMarks = 0; diskMarks.flip (sys.initVol - 1);                      // the volume of Initial Load
    ldStart (true);
    return ldSt != LdSt::Idle;
}

bool Ui::ldTick (int ms)
{
    if (ldDialog()) return false;
    ldMs += ms;
    if (ldSt == LdSt::Scan)
    {
        if (ldMs < (ldHd >= 0 ? 0 : 1200)) return false;                             // hard disk / CD: no simulated wait (user 18.12. 17:16)
        ldMs = 0; ldAsked = false; ldSt = LdSt::Please; ldDiskNo = ldScript.empty() ? 0 : ldScript[0].disk;
        if (ldHd >= 0) { ldSt = LdSt::Working; if (ldNext < (int) ldScript.size() && ldScript[(size_t) ldNext].text.empty()) ++ldNext; }   // hard disk / CD: no disk change
        if (! ldLog.empty()) ldLog.pop_back();                                      // the Cancel hint is only shown while scanning
        return true;
    }
    if (ldSt == LdSt::Please)
    {
        if (diskImgs.find (ldDiskNo) == diskImgs.end())
        {
            if (ldMs >= 600 && ! ldAsked) { ldAsked = true; if (onOpenImage) onOpenImage(); }          // disk not in the drive: the Finder dialog opens at once
            return false;
        }
        if (ldMs < 900) return false;
        ldMs = 0; ldSt = LdSt::Working; if (ldNext < (int) ldScript.size() && ldScript[(size_t) ldNext].text.empty()) ++ldNext;
        return true;
    }
    if (ldNext >= (int) ldScript.size())
    {
        if (ldHd < 0 && ldMs < 400) return false;
        ldSt = LdSt::Idle; ldMs = 0; diskMarks = 0;                                    // the marks of this load are cleared (user 18.12. 17:16)
        if (ldClear || ! memLoaded) { memVol = DiskVolume(); memVol.hasMap = false; perfX.clear(); }
        bool firstV = memVol.samples.empty() && memVol.patchKey.empty();
        int perfBefore = 0;
        for (int vi : ldVols)
        {
            perfBefore = (int) memVol.perfMaps.size();
            DiskVolume v = ldHd >= 0 ? ldHdVols[(size_t) vi] : ldTg > 0 ? (floppy.volumes.empty() ? DiskVolume() : pickItems (floppy.volumes[0], ldTg, ldItems)) : floppy.volumes[(size_t) vi];   // floppy: taken now, with the disks added meanwhile
            for (const auto& k : ldSkipped) if (k.first == vi && k.second < (int) v.samples.size()) { auto& sm = v.samples[(size_t) k.second]; sm.pcm.clear(); sm.haveBlocks = 0; sm.complete = false; }
            if (ldTg >= 5) { applyParams (memVol, v, ldTg); firstV = false; continue; }      // PrPM / PaPM / PfPM: only the parameters (manual)
            if (firstV) { memVol = v; firstV = false; } else appendVolume (memVol, v, ldClear ? 0 : ldPolicy);
        }
        memLoaded = true; curPartial = 0;
        if (! memVol.perfMaps.empty()) { curPerf = std::min (perfBefore, (int) memVol.perfMaps.size() - 1); const auto& m = memVol.perfMaps[(size_t) curPerf]; for (int p = 0; p < 16; ++p) { part[p] = PartSt(); part[p].patch = m.patch[p]; part[p].ch = std::max (1, m.chan[p]); cuOff[p] = m.chan[p] == 0; part[p].lev = m.level[p]; } }
        if (onSound) onSound (std::make_shared<const DiskVolume> (memVol));
        sendAllParts(); publishParts();
        if (onMemStore) onMemStore();                                                     // non-volatile memory: the new content is saved at once (user 12.12.)
        return true;
    }
    const auto& ev = ldScript[(size_t) ldNext];
    if (ev.text.empty()) { if (ldHd >= 0) { ++ldNext; return true; } ldMs = 0; ldAsked = false; ldDiskNo = ev.disk; ldSt = LdSt::Please; return true; }
    if (ldMs < (ldHd >= 0 ? 3000 / std::max (1, (int) ldScript.size()) : 100 + ev.blocks * 8)) return false;   // hard disk / CD: the whole load takes about 3 s, the entries stay readable (user 18.12. 17:25)
    ldMs = 0; ++ldNext;
    if (ldFull || ev.sec > ldIntSec + 1e-9)                                         // "Error:Wave Memory Full": this and the following samples are loaded incompletely (manual)
    {
        if (! ldFull) { ldFull = true; ldLog.push_back ("Error:Wave Memory Full"); }
        ldSkipped.insert ({ ev.vi, ev.si });
        return true;
    }
    ldLog.push_back (ev.text); ldCount += ev.blocks; ldIntSec = std::max (0.0, ldIntSec - ev.sec);
    return true;
}

void Ui::drawLoadDialog (Screen& s) const
{
    if (! ldDialog()) return;
    const int T = 7, b0 = 8, b1 = 31, bottom = 138;
    const int x = b0 * kCellW - 8, w = (b1 - b0 + 1) * kCellW + 16, y = T * kCellH - 4, h = bottom - y;
    blankCells (s, x, y, w, h);
    s.fill (x + 8, y + 4, w, h, Black);
    s.fill (x, y, w, h, Black); s.fill (x + 2, y + 1, w - 4, h - 2, White); s.fill (x + 6, y + 3, w - 12, h - 6, Black);
    s.dither (x + 8, y + 4, w - 16, h - 8, Black, Blue);
    s.fill (x + 8, T * kCellH, w - 16, kCellH, White); s.text (T, b0 + 1, "Confirmation", Black);
    s.text (9, 11, wvAsk ? "[- Selected File -]" : "[- Marked Files -]", Cyan);
    if (ldSt == LdSt::SameName) { s.text (11, 14, "Same Name!", Yellow); s.text (12, 14, "Overwrite ?", Yellow); }          // guess: wording from the manual "(Same Name! Overwrite?)", layout like the Clear dialog
    else { s.text (11, 10, "Clear Internal Memory", Yellow); s.text (12, 12, "Before Loading ?", Yellow); }
    static const int bx[3] = { 171, 283, 379 }, bw[3] = { 90, 75, 106 };
    static const char* lb[3] = { "Yes", "No", "Cancel" };
    const int hv = ldButton (mx, my);
    for (int i = 0; i < 3; ++i)
    {
        const bool hot = hv == i + 1; const int len = (int) std::string (lb[i]).size();
        s.frame (bx[i], 116, bw[i], 14, Cyan); if (hot) s.fill (bx[i] + 6, 119, bw[i] - 12, 8, Cyan);      // hover as measured on the Mark confirmation (photo 15.12. 13:21): frame stays, a cyan block 4 px inside over the text row, text blue (user 13:28: all cyan buttons)
        s.textPx (bx[i] + (bw[i] - len * kCellW) / 2, 119, lb[i], hot ? Magenta : Cyan, kCellW);
        if (hot) ditherText (s, bx[i], 116, bw[i], 14);
    }
}

static void tgIdField (Screen& s, int col, const std::string& code, const std::string& val, bool hov)    // "TG[Volm]" / "ID[All]": brackets yellow, value white (photo 18.12. 15:03); pointer on it: blue on white (user 18.12. 17:16)
{
    s.text (5, col, code + "[", Yellow);
    const int vc = col + (int) code.size() + 1, n = (int) val.size();
    if (hov) s.cellFill (5, vc, n, 1, White);
    s.text (5, vc, val, hov ? Blue : White); s.text (5, vc + n, "]", Yellow);
}

void Ui::drawDiskSave (Screen& s) const
{
    if (hdSaveMode())                                                                              // hard disk image (18.12., photos 14:39 / 14:40 / 15:01)
    {
        const bool cdHover = onDiskCd (mx, my) && overlay == Overlay::None && svSt == SvSt::Idle;
        const auto dl = driveList();
        static const char* const tc[5] = { "Volm", "Pfom", "Pach", "Prtl", "Samp" };
        const bool row5 = overlay == Overlay::None && svSt == SvSt::Idle && my >= 5 * kCellH && my < 6 * kCellH;
        tgIdField (s, 1, "TG", tc[std::max (0, std::min (4, svTg))], row5 && mx >= 16 && mx < 144); tgIdField (s, 11, "ID", svId.empty() ? std::string ("Thr") : svId, row5 && mx >= 176 && mx < 288); s.text (5, 20, "CD[", Yellow);
        if (cdHover) s.cellFill (5, 23, 16, 1, White);
        s.text (5, 23, dl[(size_t) diskCd].label, cdHover ? Blue : White); s.text (5, 39, "]", Yellow);
        const auto list = svHdList(); const int n = (int) list.size();
        int marked = 0; for (int i = 0; i < n && i < (int) svHdMark.size(); ++i) marked += svHdMark[(size_t) i] ? 1 : 0;
        s.cellFill (7, 0, 30, 1, Yellow); s.field (7, 1, 8, std::to_string (n) + "files", Blue, -1, Align::Right); s.text (7, 23, "Time", Blue); s.text (7, 28, "P#", Blue);
        if (svBusy())
        {
            s.text (4, 1, "Save....", White); s.text (4, 9, svHdName, White);
            char b2[16]; std::snprintf (b2, sizeof b2, "%d/%4d", 1, 1); s.text (4, 33, b2, White);
            if (svSt == SvSt::SameName || svSt == SvSt::CantExec) { s.text (8, 0, svHead ("# File Scanning"), Yellow); s.text (9, 0, "#  <[EXIT] for Cancel>", Yellow); }    // photo 14:54: the scan stands behind the question
            else
            {
                const int from = std::max (0, (int) svLog.size() - 16);
                for (int i = from; i < (int) svLog.size(); ++i)
                {
                    const int r = 8 + i - from;
                    if (svLog[(size_t) i].first == 0) s.text (r, 0, svLog[(size_t) i].second, Yellow); else s.text (r, 3, svLog[(size_t) i].second, White);
                }
            }
        }
        else
        {
            const int hr = overlay == Overlay::None && mx >= 6 * kCellW && mx < 22 * kCellW && my >= 8 * kCellH && my < 24 * kCellH ? my / kCellH - 8 : -1;
            for (int r0 = 0; r0 < 16; ++r0)
            {
                const int i = r0 + svTop, r = 8 + r0;
                if (r0 == hr) s.cellFill (r, 6, 16, 1, White);
                if (i >= n) continue;
                s.field (r, 1, 3, std::to_string (i + 1), White, -1, Align::Right);
                s.textPx (64, r * kCellH, ":", White);                                  // colon after the number (user 19.12.)
                if (i < (int) svHdMark.size() && svHdMark[(size_t) i]) s.text (r, 5, "\x90", White);
                s.text (r, 6, list[(size_t) i].first.substr (0, 16), r0 == hr ? Blue : White);
                s.field (r, 24, 3, timeStr (list[(size_t) i].second), White, -1, Align::Right);
            }
        }
        char buf[32];
        s.cellFill (7, 31, 9, 1, Yellow); s.field (7, 31, 9, "Int.", Blue, -1, Align::Center);
        std::snprintf (buf, sizeof buf, "%.1f", std::max (0.0, freeSec())); for (char* q = buf; *q; ++q) if (*q == '.') *q = ',';
        s.field (8, 31, 9, std::string (buf) + "sec", Cyan, -1, Align::Right);
        s.cellFill (9, 31, 9, 1, Yellow); s.field (9, 31, 9, "Disk", Blue, -1, Align::Center);
        std::snprintf (buf, sizeof buf, "%.1f", dl[(size_t) diskCd].freeSec); for (char* q = buf; *q; ++q) if (*q == '.') *q = ',';
        s.field (10, 31, 9, std::string (buf) + "sec", Cyan, -1, Align::Right);
        s.cellFill (11, 31, 9, 1, Yellow); s.field (11, 31, 9, "Marked", Blue, -1, Align::Center);
        s.field (12, 31, 9, std::to_string (marked), Cyan, -1, Align::Right);
        drawKeys (s, { "\001AllOn", "---", "Save", sys.overwrite ? "\001OW On" : "\001OW Off", "VolInfo" });
        return;
    }
    {
        const bool cdHover = onDiskCd (mx, my) && overlay == Overlay::None && svSt == SvSt::Idle;
        const auto dl = driveList();
        const std::string lab = diskCd >= 0 && diskCd < (int) dl.size() && diskCd != 9 ? dl[(size_t) diskCd].label : std::string ("FDD:-FloppyDisk-");   // the floppy (image) = FDD
        tgIdField (s, 1, "TG", "Volm", false); tgIdField (s, 11, "ID", "Thr", false); s.text (5, 20, "CD[", Yellow);      // floppy: fixed (no selection)
        if (cdHover) s.cellFill (5, 23, 16, 1, White);
        s.text (5, 23, lab, cdHover ? Blue : White); s.text (5, 39, "]", Yellow);
    }
    if (svBusy()) s.text (4, 1, "Save....- Marked Files -", White);
    const int n = diskOk() ? std::min (16, (int) floppy.volumes.size()) : 0;
    s.cellFill (7, 0, 30, 1, Yellow); s.field (7, 2, 7, std::to_string (n) + "files", Blue, -1, Align::Right); s.text (7, 23, "Time", Blue); s.text (7, 28, "P#", Blue);
    int marked = 0;
    double used = 0;
    for (int i = 0; i < n; ++i) { if ((saveMarks >> i) & 1u) ++marked; used += std::floor (floppy.volumes[(size_t) i].usedSec * 10.0 + 0.5) / 10.0; }
    if (svBusy())
    {
        const bool scanLog = svSt == SvSt::Scan || svSt == SvSt::Confirm || svLog.empty();       // photos: scanning and the confirmation stand over the scan log with its cancel hint
        if (scanLog) { s.text (8, 0, svHead ("# File Scanning"), Yellow); s.text (9, 0, "#  <[EXIT] for Cancel>", Yellow); }
        const int from = std::max (0, (int) svLog.size() - 16);
        for (int i = scanLog ? (int) svLog.size() : from; i < (int) svLog.size(); ++i)
        {
            const int r = 8 + i - from;
            if (svLog[(size_t) i].first == 0) s.text (r, 0, svLog[(size_t) i].second, Yellow);
            else s.text (r, 3, svLog[(size_t) i].second, White);
        }
    }
    else
    {
        const int hr = overlay == Overlay::None && mx >= 6 * kCellW && mx < 22 * kCellW && my >= 8 * kCellH && my < 24 * kCellH ? my / kCellH - 8 : -1;
        if (hr >= 0 && hr >= n) s.cellFill (8 + hr, 6, 16, 1, White);                           // the bar also runs over empty rows
        for (int i = 0; i < n; ++i)
        {
            const int r = 8 + i, mk = (saveMarks >> i) & 1u;
            const auto& v = floppy.volumes[(size_t) i];
            s.field (r, 2, 2, std::to_string (i + 1), White, -1, Align::Right);
            s.textPx (64, r * kCellH, ":", White);                                      // colon after the number (user 19.12.)
            if (mk) s.text (r, 5, "\x90", White);
            if (i == hr) s.cellFill (r, 6, 16, 1, White);
            s.text (r, 6, v.id + ":" + v.name, i == hr ? Blue : White);
            s.field (r, 24, 3, timeStr (v.usedSec), White, -1, Align::Right);
        }
    }
    char buf[32];
    s.cellFill (7, 31, 9, 1, Yellow); s.field (7, 31, 9, "Int.", Blue, -1, Align::Center);
    std::snprintf (buf, sizeof buf, "%.1f", std::max (0.0, 363.8 - used)); for (char* q = buf; *q; ++q) if (*q == '.') *q = ',';
    s.field (8, 31, 9, std::string (buf) + "sec", Cyan, -1, Align::Right);
    s.cellFill (9, 31, 9, 1, Yellow); s.field (9, 31, 9, "Disk", Blue, -1, Align::Center);
    s.field (10, 31, 9, "****.sec", Cyan, -1, Align::Right);
    s.cellFill (11, 31, 9, 1, Yellow); s.field (11, 31, 9, "Marked", Blue, -1, Align::Center);
    s.field (12, 31, 9, std::to_string (marked), Cyan, -1, Align::Right);
    drawKeys (s, { "\001AllOn", "---", "Save", sys.overwrite ? "\001OW On" : "\001OW Off", "VolInfo" });
}

void Ui::drawSaveDialog (Screen& s) const
{
    if (! svDialog()) return;
    int T = 5, b0 = 7, b1 = 31, bottom = 154;
    if (svSt == SvSt::SameName) { T = 5; b0 = 9; b1 = 29; bottom = 156; }                         // photo 18.12. 14:54
    else if (svSt == SvSt::NameAsk || svSt == SvSt::CantExec) { T = 7; bottom = 148; }
    else if (svSt == SvSt::Caution) { T = 7; b0 = 8; b1 = 31; bottom = 148; }
    else if (svSt == SvSt::DataDisk) { T = 6; b0 = 4; b1 = 35; bottom = 154; }
    else if (svSt == SvSt::NotFmt) { T = 8; b0 = 3; b1 = 35; bottom = 138; }
    else if (svSt == SvSt::ChangeDisk) { T = 8; b0 = 2; b1 = 37; bottom = 138; }
    const int x = b0 * kCellW - 8, w = (b1 - b0 + 1) * kCellW + 16, y = T * kCellH - 4, h = bottom - y;
    blankCells (s, x, y, w, h);
    s.fill (x + 8, y + 4, w, h, Black);                                                  // shadow
    s.fill (x, y, w, h, Black); s.fill (x + 2, y + 1, w - 4, h - 2, White); s.fill (x + 6, y + 3, w - 12, h - 6, Black);
    s.dither (x + 8, y + 4, w - 16, h - 8, Black, Blue);
    s.fill (x + 8, T * kCellH, w - 16, kCellH, White); s.text (T, b0 + 1, "Confirmation", Black);
    if (svSt == SvSt::SameName)
    {
        s.cellFill (7, 10, 19, 1, Yellow); s.text (7, 12, "Same Name Found", Blue);
        static const char* lab[5] = { "Volume:", "Performance:", "Patch:", "Partial:", "Sample:" };
        for (int i = 0; i < 5; ++i)
        {
            const int c = svHdCnt.same[i];
            if (c > 0) s.text (9 + i, 10, "\x90", Cyan);
            s.text (9 + i, 11, lab[i], White); s.field (9 + i, 25, 4, std::to_string (c), White, -1, Align::Right);
        }
        s.text (15, 14, "Overwrite ?", Yellow);
        static const int bx[3][2] = { { 154, 92 }, { 266, 76 }, { 362, 108 } }; static const char* bl[3] = { "Yes", "No", "Cancel" };
        const int hb = svSnButton (mx, my);
        for (int b = 0; b < 3; ++b)
        {
            s.fill (bx[b][0], 134, bx[b][1], 14, Cyan); s.fill (bx[b][0] + 2, 135, bx[b][1] - 4, 12, hb == b + 1 ? Cyan : Blue);
            const int tw = (int) std::string (bl[b]).size() * kCellW;
            s.textPx (bx[b][0] + (bx[b][1] - tw) / 2, 17 * kCellH + 1, bl[b], hb == b + 1 ? Blue : Cyan, 16);          // photo: text centred in the button
        }
        return;
    }
    if (svSt == SvSt::CantExec) { s.text (10, dlgHeadCol, dlgHead, Red); s.text (12, 12, tsMsg, Cyan); }                 // photo d7b28a8f (message texts of the OS table 0xc0a80 / 0xc0b55)
    else if (svSt == SvSt::NameAsk)
    {
        s.cellFill (9, 12, 16, 1, Red); s.text (9, 12, "Please set name.", Black);
        s.text (10, 10, "How about this name ?", Cyan);
        s.text (12, 11, "[" + std::string ("NEW:Unnamed") + std::string (5, ' ') + "]", Cyan);
    }
    else if (svSt == SvSt::Confirm)
    {
        int nv = 0, np = 0, nt = 0, na = 0, nm = 0, blocks = 0;
        for (size_t i = 0; i < floppy.volumes.size() && i < 16; ++i)
            if ((saveMarks >> i) & 1u) { const auto& v = floppy.volumes[i]; ++nv; np += v.nPerf; nt += v.nPatch; na += v.nPartial; nm += v.nSample; blocks += (int) (v.mem.size() / kBlockWords); }
        s.cellFill (7, 8, 23, 1, Yellow); s.text (7, 9, "Save:- Marked Files -", Blue);
        s.text (8, 8, "Total:", Cyan);
        s.text (9, 9, std::to_string (std::max (1, (blocks + 145) / 146)) + "(HD)", Cyan);
        s.text (10, 9, std::to_string (std::max (1, (blocks + 71) / 72)) + "(DD)", Cyan);
        s.fill (234, 64, 2, 40, White);
        static const char* lab[5] = { "Volume:", "Performance:", "Patch:", "Partial:", "Sample:" };
        const int val[5] = { nv, np, nt, na, nm };
        for (int i = 0; i < 5; ++i) { s.text (8 + i, 15, lab[i], White); s.field (8 + i, 27, 4, std::to_string (val[i]), White, -1, Align::Right); }
        s.text (14, 12, "Are You Sure ?", Yellow);
    }
    else if (svSt == SvSt::Caution)
    {
        s.cellFill (9, 9, 11, 1, Red); s.text (9, 9, "! CAUTION !", Black);
        s.text (11, 9, "This is a System Disk.", White); s.text (13, 12, "Are you sure ?", Yellow);
    }
    else if (svSt == SvSt::DataDisk)
    {
        s.cellFill (8, 5, 11, 1, Red); s.text (8, 5, "! CAUTION !", Black);
        s.text (10, 5, "This is Sound Data Disk.", White); s.text (11, 5, "You will lose all the existing", White); s.text (12, 5, "in this Disk.", White);
        s.text (14, 9, "Are you really sure ?", Yellow);
    }
    else if (svSt == SvSt::NotFmt)
    {
        s.text (10, 4, "Current Drive is not formatted.", White); s.text (12, 7, "Do you need to format ?", Yellow);
    }
    else
    {
        s.cellFill (10, 3, 18, 1, Yellow); s.text (10, 4, "Saving to Floppy", Blue);
        s.text (12, 3, "Please Change Disk, and Continue ?", Yellow);
    }
    int r[2][4]; svRects (r);
    const int hv = svButton (mx, my);
    for (int i = 0; i < (svSt == SvSt::CantExec ? 1 : 2); ++i)
    {
        const bool hot = hv == i + 1;
        s.frame (r[i][0], r[i][1], r[i][2], r[i][3], Cyan); if (hot) s.fill (r[i][0] + 6, r[i][1] + 3, r[i][2] - 12, 8, Cyan);      // (same hover rule)
        const std::string lb = svSt == SvSt::CantExec ? "OK" : i == 0 ? "Yes" : "No";
        s.textPx (r[i][0] + (r[i][2] - (int) lb.size() * kCellW) / 2, r[i][1] + 3, lb, hot ? Magenta : Cyan, kCellW);
        if (hot) ditherText (s, r[i][0], r[i][1], r[i][2], r[i][3]);
    }
}

int Ui::envFieldAt (int x, int y) const
{
    if (isSysPrm())                                                                      // System Parameter 1/2: the whole row (cols 3-36) is the field; Preview note / velocity: the 3-cell value
    {
        if (overlay != Overlay::None || selSample || ascii || x < 0 || y < 0) return -1;
        const int r = y / kCellH, c = x / kCellW;
        if (sysDump) return -1;
        if (pageId == "SysVolID")
        {
            if (r == 7 && c >= 19 && c <= 36) return 265;
            if (r == 8 && c >= 19 && c <= 23) return 266;
            if (r >= 11 && r <= 12 && c >= 7 && c <= 18) return 260 + r - 11;
            if (r >= 11 && r <= 13 && c >= 24 && c <= 35) return 262 + r - 11;
            return -1;
        }
        if (pageId == "SysMIDI")
        {
            if (r >= 19 && r <= 22) for (int j = 0; j < 4; ++j) { if (c >= 4 + 4 * j && c < 7 + 4 * j) return 250 + (r - 19) * 4 + j; if (c >= 24 + 4 * j && c < 27 + 4 * j) return 250 + (r - 19 + 4) * 4 + j; }
            if (r == 16 && c >= 16 && c <= 36) return 246;
            if (c < 3 || c > 36) return -1;
            return r >= 7 && r <= 9 ? 240 + r - 7 : r >= 11 && r <= 13 ? 243 + r - 11 : -1;
        }
        if (c < 3 || c > 36) return -1;
        if (pageId == "SysSCSI")
        {
            static const int lm[8] = { 230, 231, 232, 233, -1, 234, 235, 236 };                                     // rows 7-14
            return r >= 7 && r <= 14 ? lm[r - 7] : -1;
        }
        if (pageId == "SysPRM")
        {
            static const int lm[13] = { 200, 201, 202, 203, -1, 204, 205, 206, -1, 207, 208, 209, 210 };            // rows 7-19
            return r >= 7 && r <= 19 ? lm[r - 7] : -1;
        }
        if (r == 10) return 228;
        if (r == 14) return 229;
        if (r == 8 || r == 9) for (int k = 0; k < 4; ++k) if (c >= 16 + 6 * k && c < 19 + 6 * k) return (r == 8 ? 220 : 224) + k;
        return -1;
    }
    if (pageId == "Sampling")
    {
        if (overlay != Overlay::None || selSample || ascii || sampSt != SampSt::Idle || svBusy()) return -1;
        const int r = y / kCellH;
        if (r >= 7 && r <= 12 && x >= 2 * kCellW && x < 20 * kCellW) return 100 + (r - 7);              // Mode .. Normalize
        if (r >= 7 && r <= 11 && x >= 22 * kCellW && x < 39 * kCellW) return 106 + (r - 7);             // Input .. Digital ATT
        if (r == 14 && x < 10 * kCellW && x >= kCellW) return 111;                                       // [EQ ON ] / [BYPASS]
        if (r == 15 || r == 16)
        {
            const int k = x >= 15 * kCellW && x < 20 * kCellW ? 0 : x >= 22 * kCellW && x < 26 * kCellW ? 1 : x >= 28 * kCellW && x < 32 * kCellW ? 2 : x >= 35 * kCellW && x < 38 * kCellW ? 3 : -1;
            return k < 0 ? -1 : 112 + (r - 15) * 4 + k;
        }
        return -1;
    }
    if (pageId == "PartialQS")
    {
        if (overlay != Overlay::None || selSample || ascii || ! partOk() || curPartial >= (int) mem().partials.size()) return -1;
        const int r = y / kCellH;
        if (r < 15 || r > 16) { if (r != 14) return -1; }
        const int col = x < 13 * kCellW ? 0 : x < 26 * kCellW ? 1 : x >= 27 * kCellW ? 2 : -1;
        if (col < 0 || (x < kCellW)) return -1;
        static const int idm[3][3] = { { -1, 71, 72 }, { 73, 74, 75 }, { 76, 77, 78 } };
        return idm[col][r - 14];
    }
    if (pageId == "PatchSplit")
    {
        if (! patchHave() || overlay != Overlay::None || selSample || ascii) return -1;
        const int r = y / kCellH;
        if (r == 5 && x >= 21 * kCellW && x < 24 * kCellW) return 14;
        if (r != 7) return -1;
        if (x < kCellW) return -1;                                                               // column 0: List/Name switch of the partial
        return x < 6 * kCellW ? 40 : x < 25 * kCellW ? 41 : x >= 26 * kCellW && x < 29 * kCellW ? 42 : x >= 30 * kCellW && x < 33 * kCellW ? 43 : x >= 35 * kCellW ? 44 : -1;
    }
    if (pageId == "PatchControl")
    {
        if (! patchHave() || overlay != Overlay::None || selSample || ascii) return -1;
        const int r = y / kCellH;
        if (r == 5 && x >= 21 * kCellW && x < 24 * kCellW) return 14;
        if (x < 330) return r == 7 ? 20 : r == 9 ? 21 : r == 10 ? 22 : r == 11 ? 23 : r == 12 ? 24 : -1;
        static const int mr[24] = { 0, 1, 2, 3, -1, 4, 5, 6, 7 };                                // rows 15-23 (row 19 empty)
        if (r < 15 || r > 23 || mr[r - 15] < 0 || x < 336 || x >= 624 || (x - 336) % 80 >= 48) return -1;
        const int m = mr[r - 15], c = (x - 336) / 80;
        return DiskVolume::kCtlOff[m][c] ? 30 + m * 4 + c : -1;
    }
    if (pageId == "PatchCommon")
    {
        if (! patchHave() || overlay != Overlay::None || selSample || ascii) return -1;
        const int r = y / kCellH;
        if (r == 5 && x >= 21 * kCellW && x < 24 * kCellW) return 14;                            // PG#
        static const int lm[16] = { 0, 1, 2, 3, 4, 5, 6, 7, -1, 8, -1, 9, 10, 11, 12, 13 };      // rows 7-22
        return x < 330 && r >= 7 && r <= 22 ? lm[r - 7] : -1;
    }
    if (pageId == "PartialCommon" || pageId == "PartialLFO" || pageId == "PartialSMT")
    {
        if (overlay != Overlay::None || selSample || ascii || ! partHave()) return -1;
        const int r = y / kCellH;
        if (pageId == "PartialCommon")
        {
            static const int lm[7] = { 40, 41, 42, -1, 43, 44, 45 };                             // rows 7-13
            return x < 330 && r >= 7 && r <= 13 ? lm[r - 7] : -1;
        }
        if (pageId == "PartialLFO")
        {
            static const int lm[13] = { 50, -1, 51, 52, -1, 53, 54, 55, -1, 56, 57, 58, 59 };     // rows 7-19
            return x < 330 && r >= 7 && r <= 19 ? lm[r - 7] : -1;
        }
        const int k = r >= 8 && r <= 11 ? r - 8 : r >= 14 && r <= 17 ? r - 14 : -1;
        if (k < 0) return -1;
        if (r <= 11 && x >= 6 * kCellW && x < 25 * kCellW) return 96 + k;
        if (r <= 11) return x >= 27 * kCellW && x < 31 * kCellW ? 60 + k : x >= 32 * kCellW && x < 35 * kCellW ? 64 + k : x >= 36 * kCellW && x < 39 * kCellW ? 68 + k : -1;
        static const int c0[6] = { 6, 10, 16, 22, 29, 36 };
        for (int j = 0; j < 6; ++j) if (x >= c0[j] * kCellW && x < (c0[j] + 3) * kCellW) return 72 + j * 4 + k;
        return -1;
    }
    if (! isEnvPage() || overlay != Overlay::None || selSample || ascii || ! partHave() || curPartial >= (int) mem().partials.size()) return -1;
    const bool tvf = pageId == "PartialTVF";
    const int r = y / kCellH;
    if (r >= 20 && r <= 23)
    {
        if (x >= 64 && x < 112) return 20 + (r - 20);
        if (x >= 144 && x < 192) return (! tvf && r == 23) ? -1 : 30 + (r - 20);
        return -1;
    }
    if (tvf)
    {
        static const int lm[18] = { -1, -1, -1, -1, -1, -1, -1, 0, 1, 2, 3, 4, 5, 6, -1, 7, 8, 9 };
        if (r >= 7 && r <= 17) { if (x < 330) return lm[r]; if (x >= 528 && r >= 15) return 10 + (r - 15); }
    }
    else
    {
        static const int lm[16] = { -1, -1, -1, -1, -1, -1, -1, 0, 1, 2, 3, -1, -1, 4, 5, 6 };
        if (r >= 7 && r <= 15 && x < 330) return lm[r];
    }
    return -1;
}

static const int kEnvX0 = 233, kEnvBase = 188;
bool Ui::envPoints (int px[4], int py[4]) const
{
    if (! isEnvPage() || ! partHave() || curPartial >= (int) mem().partials.size()) return false;
    const auto& v = mem();
    const auto& pa = v.partials[(size_t) std::max (0, std::min ((int) v.partials.size() - 1, curPartial))];
    const bool tvf = pageId == "PartialTVF";
    const int* L = tvf ? pa.tvfL : pa.tvaL; const int* T = tvf ? pa.tvfT : pa.tvaT;
    auto ly = [&] (int lv) { return kEnvBase - (int) std::lround (lv * 31.0 / 127.0); };
    double x = kEnvX0;
    for (int k = 0; k < 3; ++k) { x += T[k] * 0.68; px[k] = (int) std::lround (x); py[k] = ly (L[k + 1]); }
    px[3] = px[2] + 16 + (int) std::lround (T[3] * 0.68); py[3] = ly (L[0]);
    return true;
}

int Ui::envHit (int x, int y) const
{
    int px[4], py[4];
    if (! onEnvGraph (x, y) || ! envPoints (px, py)) return -1;
    int best = -1, bd = 1 << 30;
    for (int k = 0; k < 4; ++k)
    {
        const int dx = std::abs (x - px[k]), dy = std::abs (y - py[k]);
        if (dx > 7 || dy > 4) continue;
        const int d = dx * dx + dy * dy * 6;
        if (d <= bd) { bd = d; best = k; }                          // on a tie (points on top of each other) the later point wins
    }
    return best;
}

bool Ui::envDragTo (int x, int y)
{
    if (sliderDrag == 109 && pageId == "Sampling")                                      // the red threshold arrow over the level meter
        return setEnv (109, (int) std::lround (std::max (0, std::min (15, (x - 224) / 16)) * 127.0 / 15.0));
    if (sliderDrag >= 0 && (isPatchPage() || pageId == "PartialCommon" || pageId == "PartialLFO"))
    {
        int lo, hi;
        if (! envRef (sliderDrag, lo, hi)) return false;
        const bool bip = lo < 0;
        const double R = bip ? (double) std::max (-lo, hi) : (double) hi;
        return setEnv (sliderDrag, bip ? (int) std::lround ((x - 488) * R / 126.0) : (int) std::lround ((x - 360) * R / 256.0));
    }
    if (sliderDrag >= 0)
    {
        const bool tvf = pageId == "PartialTVF";
        const bool bip = tvf ? sliderDrag >= 3 : true;                 // TVF: cutoff and resonance 0-127, the others -63..63
        const int v = bip ? (int) std::lround ((x - 488) / 2.0) : (int) std::lround ((x - 360) * 127.0 / 256.0);
        return setEnv (sliderDrag, v);
    }
    int px[4], py[4];
    if (envDrag < 0 || ! envPoints (px, py)) return false;
    auto& v = mem();
    auto& pa = v.partials[(size_t) std::max (0, std::min ((int) v.partials.size() - 1, curPartial))];
    const bool tvf = pageId == "PartialTVF";
    int* L = tvf ? pa.tvfL : pa.tvaL; int* T = tvf ? pa.tvfT : pa.tvaT;
    const int k = envDrag;
    const int prevX = k == 0 ? kEnvX0 : k == 3 ? px[2] + 16 : px[k - 1];
    const int nt = std::max (0, std::min (127, (int) std::lround ((x - prevX) / 0.68)));
    const int nl = std::max (0, std::min (127, (int) std::lround ((kEnvBase - y) * 127.0 / 31.0)));
    bool ch = T[k] != nt;
    T[k] = nt;
    if (k < 3) { ch = ch || L[k + 1] != nl; L[k + 1] = nl; }
    else if (tvf) { ch = ch || L[0] != nl; L[0] = nl; }                // TVA: the end level stays 0
    if (ch && onSound) onSound (std::make_shared<const DiskVolume> (v));
    return ch;
}

int* Ui::envRef (int id, int& lo, int& hi)
{
    lo = 0; hi = 127;
    if (isSysPrm())
    {
        switch (id)
        {
            case 200: hi = 2; return &sys.freq;
            case 201: lo = -50; hi = 50; return &sys.tune;
            case 202: return &sys.level;
            case 203: lo = -50; hi = 50; return &sys.lcd;
            case 204: hi = 3; return &sys.outMode;
            case 205: hi = 1; return &sys.assign;
            case 206: hi = 3; return &sys.booster;
            case 207: hi = 1; return &sys.timeDisp;
            case 208: hi = 1; return &sys.recover;
            case 209: hi = 1; return &sys.contPan;
            case 210: hi = 1; return &sys.analogMon;
            case 228: hi = 1; return &sys.pvMode;
            case 229: hi = 2; return &sys.controller;
            default: break;
        }
        if (id >= 250 && id < 282) { lo = 1; hi = 95; return &sys.eqCc[(id - 250) / 4][(id - 250) % 4]; }          // (range guessed: control change #1-95)
        switch (id)
        {
            case 240: hi = 16; return &sys.ctlCh;
            case 241: hi = 1; return &sys.ctlMode;
            case 242: hi = 1; return &sys.thru;
            case 243: hi = 31; return &sys.devId;
            case 244: hi = 1; return &sys.exRx;
            case 245: hi = 8; return &sys.interval;
            case 246: hi = std::max (0, (int) mem().samples.size() - 1); return &sys.srcSmp;
            case 230: hi = 7; return &sys.scsiId;
            case 231: hi = 8; return &sys.initDrive;
            case 232: hi = 64; return &sys.initVol;
            case 233: hi = 9; return &sys.bootDrive;
            case 234: hi = 1; return &sys.fastDel;
            case 235: hi = 1; return &sys.overwrite;
            case 236: hi = 7; return &sys.cdp;                                                     // CDP Driver Type Off, 1-7 (manual OP-760-1)
            default: break;
        }
        if (id >= 220 && id < 224) { lo = 21; hi = 108; return &sys.pvNote[id - 220]; }          // A_0 .. C_8
        if (id >= 224 && id < 228) return &sys.pvVel[id - 224];
        return nullptr;
    }
    if (pageId == "Sampling")
    {
        switch (id)
        {
            case 100: hi = 1; return &smpMono;
            case 101: lo = 21; hi = 108; return &smpKey;
            case 102: hi = 5; return &smpFreq;
            case 103: qsTmp = smpTimeEff(); lo = 1; hi = std::max (1, smpMaxTenths()); return &qsTmp;
            case 104: hi = 10; return &smpPreH;
            case 105: hi = 1; return &smpNormOff;
            case 107: hi = 3; return &smpType;
            case 108: hi = 1; return &smpSrc;
            case 109: return &smpThr;
            case 110: hi = 10; return &smpAtt;
            case 111: hi = 1; return &eqBypass;
            default: break;
        }
        if (id >= 112 && id < 120)
        {
            const int c = (id - 112) / 4;
            switch ((id - 112) % 4)
            {
                case 0: hi = 20; return &eqHF[c];
                case 1: lo = -12; hi = 12; return &eqHG[c];
                case 2: hi = 16; return &eqLF[c];
                default: lo = -12; hi = 12; return &eqLG[c];
            }
        }
        return nullptr;
    }
    if (pageId == "PartialQS")
    {
        if (! partOk() || curPartial >= (int) mem().partials.size()) return nullptr;
        auto& pa = mem().partials[(size_t) std::max (0, curPartial)];
        int sl = 0; while (sl < 3 && pa.smp[sl] < 0) ++sl;
        switch (id)
        {
            case 71: { lo = -48; hi = 48; const int tn = pa.tune[sl]; qsTmp = (tn - (tn % 100)) / 100; return &qsTmp; }
            case 72: { lo = -50; hi = 50; qsTmp = pa.tune[sl] % 100; return &qsTmp; }
            case 73: lo = -1; hi = 2; return &pa.tvfMode;
            case 74: return &pa.tvfCut;
            case 75: return &pa.tvfRes;
            case 76: return &pa.level;
            case 77: return &pa.tvaT[3];
            case 78: lo = 1; hi = 4; return &pa.tvaCurve;
        }
        return nullptr;
    }
    if (pageId == "PartialCommon" || pageId == "PartialLFO" || pageId == "PartialSMT")
    {
        if (id < 40 || ! partHave()) return nullptr;
        auto& pa = mem().partials[(size_t) std::max (0, std::min ((int) mem().partials.size() - 1, curPartial))];
        const int k = id >= 60 ? id % 4 : 0;       // (ids 60-99: slot = id % 4)
        switch (id)
        {
            case 40: return &pa.level;
            case 41: lo = -32; hi = 32; return &pa.pan;
            case 42: hi = 11; return &pa.outA;
            case 43: lo = -48; hi = 48; return &pa.coarse;
            case 44: lo = -50; hi = 50; return &pa.fine;
            case 45: hi = 1; return &pa.smtVel;
            case 50: hi = 7; return &pa.lfoWave;
            case 51: return &pa.lfoRate;
            case 52: return &pa.lfoDetune;
            case 53: return &pa.lfoDelay;
            case 54: hi = 63; return &pa.lfoKF;
            case 55: hi = 1; return &pa.lfoSync;
            case 56: lo = -63; hi = 63; return &pa.lfoPitch;
            case 57: lo = -63; hi = 63; return &pa.lfoTvf;
            case 58: lo = -63; hi = 63; return &pa.lfoTva;
            case 59: lo = -63; hi = 63; return &pa.lfoPan;
            default: break;
        }
        if (id >= 96 && id < 100) { lo = -1; hi = std::max (-1, (int) mem().samples.size() - 1); return &pa.smp[id - 96]; }
        if (id >= 60 && id < 64) { lo = -16; hi = 16; return &pa.kf[k]; }
        if (id >= 64 && id < 68) { lo = -48; hi = 48; const int tn = pa.tune[k]; qsTmp = (tn - (tn % 100)) / 100; return &qsTmp; }
        if (id >= 68 && id < 72) { lo = -50; hi = 50; qsTmp = pa.tune[k] % 100; return &qsTmp; }
        if (id >= 72 && id < 76) { lo = -32; hi = 36; return &pa.slotPan[k]; }
        if (id >= 76 && id < 80) return &pa.slotLevel[k];
        if (id >= 80 && id < 84) { lo = 1; hi = 126; return &pa.velLo[k]; }
        if (id >= 84 && id < 88) { lo = 2; hi = 127; return &pa.velHi[k]; }
        if (id >= 88 && id < 92) { hi = 125; return &pa.fadeL[k]; }
        if (id >= 92 && id < 96) { hi = 125; return &pa.fadeH[k]; }
        return nullptr;
    }
    if (isPatchPage())
    {
        if (! patchHave()) return nullptr;
        auto& v = mem();
        const size_t i = (size_t) std::max (0, std::min ((int) v.patchInfo.size() - 1, curPatch));
        if (v.patchPc.size() < v.patchInfo.size()) v.patchPc.resize (v.patchInfo.size(), 0);
        auto& q = v.patchInfo[i];
        switch (id)
        {
            case 0: return &q.level;
            case 1: lo = -31; hi = 32; return &q.pan;
            case 2: hi = 12; return &q.outA;
            case 3: hi = 1; return &q.prio;
            case 4: lo = -2; hi = 2; return &q.octave;
            case 5: lo = -48; hi = 48; return &q.coarse;
            case 6: lo = -50; hi = 50; return &q.fine;
            case 7: return &q.analog;
            case 8: hi = 1; return &q.oneShot;
            case 9: lo = -63; hi = 63; return &q.cutoff;
            case 10: lo = -63; hi = 63; return &q.reso;
            case 11: lo = -63; hi = 63; return &q.attack;
            case 12: lo = -63; hi = 63; return &q.release;
            case 13: lo = -63; hi = 63; return &q.vsens;
            case 14: return &v.patchPc[i];
            case 40: lo = 21; hi = 108; return &curNote;
            case 41: splitSync(); hi = (int) v.partials.size(); return &splPart;
            case 42: splitSync(); lo = 21; hi = splHi; return &splLo;
            case 43: splitSync(); lo = splLo; hi = 108; return &splHi;
            case 44: splitSync(); hi = 17; return &splType;
            case 20: lo = -1; hi = 3; return &q.smtSel;
            case 21: lo = -63; hi = 63; return &q.smtSens;
            case 22: lo = 1; hi = 95; return &q.ctrlSel;
            case 23: hi = 48; return &q.bendUp;
            case 24: hi = 48; return &q.bendDown;
        }
        if (id >= 30 && id < 62 && DiskVolume::kCtlOff[(id - 30) / 4][(id - 30) % 4]) { lo = -63; hi = 63; return &q.ctl[(id - 30) / 4][(id - 30) % 4]; }
        switch (-1)
        {
        }
        return nullptr;
    }
    if (id < 0 || ! partHave() || curPartial >= (int) mem().partials.size()) return nullptr;
    auto& v = mem();
    auto& pa = v.partials[(size_t) std::max (0, std::min ((int) v.partials.size() - 1, curPartial))];
    const bool tvf = pageId == "PartialTVF";
    int* p = nullptr;
    if (id >= 30) { p = tvf ? &pa.tvfL[(id - 30 + 1) % 4] : &pa.tvaL[(id - 30 + 1) % 4]; }
    else if (id >= 20) { p = tvf ? &pa.tvfT[id - 20] : &pa.tvaT[id - 20]; }
    else if (tvf)
    {
        switch (id)
        {
            case 0: p = &pa.tvfMode; lo = -1; hi = 2; break;
            case 1: p = &pa.tvfCut; break;
            case 2: p = &pa.tvfRes; break;
            case 3: p = &pa.tvfCutKF; lo = -63; hi = 63; break;
            case 4: p = &pa.tvfKfPt; lo = 21; hi = 108; break;
            case 5: p = &pa.tvfCurve; lo = 1; hi = 4; break;
            case 6: p = &pa.tvfCurveSens; lo = -63; hi = 63; break;
            case 7: p = &pa.tvfDepth; lo = -63; hi = 63; break;
            case 8: p = &pa.tvfVel; lo = -63; hi = 63; break;
            case 9: p = &pa.tvfPitch; lo = -63; hi = 63; break;
            case 10: p = &pa.tvfTimeVel; lo = -63; hi = 63; break;
            case 11: p = &pa.tvfKeyF; lo = -63; hi = 63; break;
            case 12: p = &pa.tvfRVel; lo = -63; hi = 63; break;
        }
    }
    else
    {
        switch (id)
        {
            case 0: p = &pa.tvaCurve; lo = 1; hi = 4; break;
            case 1: p = &pa.tvaCurveSens; lo = -63; hi = 63; break;
            case 2: p = &pa.tvaLevelKF; lo = -63; hi = 63; break;
            case 3: p = &pa.tvaKfPt; lo = 21; hi = 108; break;
            case 4: p = &pa.tvaTimeVel; lo = -63; hi = 63; break;
            case 5: p = &pa.tvaKeyF; lo = -63; hi = 63; break;
            case 6: p = &pa.tvaRVel; lo = -63; hi = 63; break;
        }
    }
    return p;
}

bool Ui::setEnv (int id, int value)
{
    int lo, hi;
    int* p = envRef (id, lo, hi);
    if (! p) return false;
    const int nv = std::max (lo, std::min (hi, value));
    if (nv == *p) return false;
    *p = nv;
    if (pageId == "PartialSMT" && smtStereo && id >= 60 && id < 96 && partHave())                  // Stereo: the partner component (1<->2, 3<->4) gets the same value (OP-760-1; not the sample select)
    {
        auto& pa = mem().partials[(size_t) std::max (0, std::min ((int) mem().partials.size() - 1, curPartial))];
        auto* base = reinterpret_cast<char*> (&pa);
        const std::ptrdiff_t off = reinterpret_cast<char*> (p) - base;
        const int k = id % 4, o = k ^ 1;
        if (off >= 0 && off + (std::ptrdiff_t) sizeof (int) <= (std::ptrdiff_t) sizeof (DiskVolume::Partial))
            *reinterpret_cast<int*> (base + off + (std::ptrdiff_t) (o - k) * (std::ptrdiff_t) sizeof (int)) = nv;     // the four slots of a value are consecutive ints
    }
    if (isPartPage() && partGlobal && patchHave())                                               // Global: every partial of the current patch gets the same value (manual Adv. p.3-24)
    {
        auto& v = mem();
        const int cp = std::max (0, std::min ((int) v.partials.size() - 1, curPartial));
        auto* base = reinterpret_cast<char*> (&v.partials[(size_t) cp]);
        const std::ptrdiff_t off = reinterpret_cast<char*> (p) - base;
        if (off >= 0 && off + (std::ptrdiff_t) sizeof (int) <= (std::ptrdiff_t) sizeof (DiskVolume::Partial) && curPatch >= 0 && curPatch < (int) v.patchKey.size())
        {
            std::set<int> used; for (auto k : v.patchKey[(size_t) curPatch]) if (k >= 0 && k < (int) v.partials.size()) used.insert (k);
            for (int q : used) if (q != cp) *reinterpret_cast<int*> (reinterpret_cast<char*> (&v.partials[(size_t) q]) + off) = nv;
        }
    }
    if (isSysPrm()) return true;                                                                 // Master Tune / Level reach the engine through syncEngine() (15.12.); Booster / Output Mode: no sound effect (GUESS: input / jack settings)
    if (pageId == "Sampling")
    {
        smpSel = id;
        if (id == 103) { smpTimeT = nv; smpTimeMax = nv >= smpMaxTenths(); }
        if (id == 100 || id == 102) smpClampTime();
        return true;
    }
    if (pageId == "PartialQS" && (id == 71 || id == 72))                                         // all sample slots of the partial get the new coarse / fine
    {
        auto& pa = mem().partials[(size_t) std::max (0, curPartial)];
        for (int k = 0; k < 4; ++k)
        {
            if (pa.smp[k] < 0) continue;
            const int c0 = (pa.tune[k] - (pa.tune[k] % 100)) / 100, f0 = pa.tune[k] % 100;
            pa.tune[k] = id == 71 ? nv * 100 + f0 : c0 * 100 + nv;
        }
    }
    if (pageId == "PartialSMT" && id >= 64 && id < 72)                                           // slot tune = coarse * 100 + fine
    {
        auto& pa = mem().partials[(size_t) std::max (0, std::min ((int) mem().partials.size() - 1, curPartial))];
        const int k = id % 4, c0 = (pa.tune[k] - (pa.tune[k] % 100)) / 100, f0 = pa.tune[k] % 100;
        pa.tune[k] = id < 68 ? nv * 100 + f0 : c0 * 100 + nv;
        if (smtStereo) pa.tune[k ^ 1] = pa.tune[k];                                              // Stereo: the partner component follows
    }
    if (pageId == "PatchCommon" && (id == 5 || id == 6))                                         // the engine plays coarse * 100 + fine cents
    {
        auto& q = mem().patchInfo[(size_t) std::max (0, std::min ((int) mem().patchInfo.size() - 1, curPatch))];
        q.tune = q.coarse * 100 + q.fine;
    }
    if (pageId == "PatchSplit") { if (id == 40) splFor = -1; return true; }
    if (onSound) onSound (std::make_shared<const DiskVolume> (mem()));        // the engine plays the edited partial from the next note on
    return true;
}

bool Ui::editEnv (int id, int dir)
{
    int lo, hi;
    const int* p = envRef (id, lo, hi);
    return p && setEnv (id, *p + (dir < 0 ? -1 : 1));
}

int Ui::sysPageAt (int x, int y) const { return (pageId == "SysPRM" || pageId == "SysPRM2") && overlay == Overlay::None && x >= 0 && y >= 0 && y / 8 == 22 && x / 16 >= 1 && x / 16 <= 8 ? (pageId == "SysPRM" ? 1 : 2) : -1; }

// System Parameter 1/2 (photos of a real S-760): "Wave Memory" line, Information line = value list of the field under the pointer (right aligned, commas take a full cell), hovered row = white bar cols 3-36
void Ui::drawSysHead (Screen& s, const std::string& info) const
{
    s.text (4, 1, "Wave Memory", Cyan); s.text (4, 14, "[Total:", Cyan); s.text (4, 22, "32Mbyte,", Cyan); s.text (4, 31, "363,8sec", Cyan); s.text (4, 38, "]", Cyan);
    if (! info.empty()) s.textPx ((38 - (int) info.size()) * kCellW, 5 * kCellH, info, Cyan, kCellW);
}

void Ui::drawSysPrm (Screen& s) const
{
    const int f = envFieldAt (mx, my);
    std::string info;
    switch (f)
    {
        case 200: info = "48,44.1,32KHz"; break;             // guess (manual: 48 / 44.1 / 32 kHz)
        case 201: case 203: info = "-50~50"; break;          // guess (manual)
        case 202: info = "0~127"; break;                     // guess (manual)
        case 204: info = "4st,MIX,1st+6outs,8outs"; break;   // photo
        case 205: info = "A/B,C/D"; break;                   // guess (manual)
        case 206: info = "-6,0,+6,+12"; break;               // photo
        case 207: case 208: case 210: info = "Off,On"; break;       // guess (photo of Continuous Pan: Off,On)
        case 209: info = "Off,On"; break;                    // photo
        case 240: info = "Off,1~16"; break;                  // guess (manual)
        case 241: info = "Perf Only,Perf/Vol"; break;        // photo
        case 242: info = "Out,Thru"; break;                  // guess (manual)
        case 243: info = "0~31"; break;                      // guess (manual)
        case 244: info = "Off,On"; break;                    // guess (manual)
        case 230: info = "0~7"; break;                       // photo
        case 231: info = "SCSI:0~SCSI:7,Floppy"; break;     // guess (manual: [SCSI:0]-[SCSI:7], [Floppy])
        case 233: info = "Default,Floppy,SCSI:0~7"; break;   // guess (manual: [Default], [Floppy], [SCSI:0]-[SCSI:7])
        case 232: info = "Off,65~128"; break;                // guess (manual)
        case 234: case 235: info = "Off,On"; break;                  // guess
        case 236: info = "Off,1~7"; break;                           // manual OP-760-1
        case 228: info = "Single,Chord"; break;              // photo
        case 229: info = "Panel,Mouse,RC100"; break;         // photo
        default: if (f >= 220 && f < 224) info = "A_0~C_8"; else if (f >= 224 && f < 228) info = "0~127"; break;       // velocity: photo; note range: guess (manual A0-C8)
    }
    if (pageId == "SysMIDI" && f >= 250 && f < 282) info = "1~95";               // guess (manual: control change #1-95)
    drawSysHead (s, info);
    if (f == 245) { s.text (5, 24, "Total", Cyan); s.text (5, 31, "32Kbyte", Cyan); }                // photo
    if (f == 246 && sys.srcSmp >= 0 && sys.srcSmp < (int) mem().samples.size())                      // photo: rate and length of the source sample
    {
        static const char* kRate[8] = { "48", "44.1", "24", "22.05", "30", "15", "32", "16" };
        const auto& sm = mem().samples[(size_t) sys.srcSmp];
        s.field (5, 20, 9, std::string (kRate[sm.fcode & 7]) + "KHz", Cyan, -1, Align::Right); s.field (5, 30, 8, timeStr (sm.sec) + "sec", Cyan, -1, Align::Right);
    }
    if (pageId == "SysPRM" || pageId == "SysPRM2") drawPageBox (s, pageId == "SysPRM" ? 1 : 2, sysPageAt (mx, my) >= 0);
    const int hr = f >= 0 && ! (f >= 220 && f < 228) && f != 246 && ! (f >= 250 && f < 282) && f < 260 ? my / kCellH : -1;
    auto bar = [&] (int row, int col, const std::string& t) { if (row == hr) s.text (row, col, t, Blue); };
    auto val = [&] (int row, const std::string& t) { s.field (row, 27, 10, t, row == hr ? Blue : White, -1, Align::Right); };
    if (hr >= 0) s.cellFill (hr, 3, 34, 1, White);
    if (pageId == "SysVolID")
    {
        const bool have = memLoaded;
        if (have) { s.text (7, 20, mem().id + ":" + mem().name, White); s.text (8, 20, sys.vid.empty() ? mem().id : sys.vid, White); }
        else s.text (8, 20, sys.vid, White);
        static const char* nm[5] = { "Volume", "Performance", "Patch", "Partial", "Sample" };
        for (int k = 0; k < 5; ++k)
        {
            const int row = k < 2 ? 11 + k : 11 + k - 2, col = k < 2 ? 7 : 24, chk = k < 2 ? 5 : 22;
            const bool h = f == 260 + k;
            if (h) { s.cellFill (row, col, 12, 1, White); s.text (row, col, nm[k], Blue); }
            if ((sys.vidMark >> k) & 1) s.text (row, chk, "\x90", White);
        }
        return;
    }
    if (pageId == "SysMIDI")
    {
        const int hrM = f >= 250 ? -1 : hr;
        struct L { int row, col; const char* t; };
        static const L lab[] = { { 7, 3, "Control Channel" }, { 8, 3, "Control Mode" }, { 9, 3, "MIDI Out/Thru" }, { 11, 3, "Device ID" }, { 12, 3, "Exclusive RX" }, { 13, 3, "Interval (Kbyte)" } };
        if (f == 246) s.cellFill (16, 16, 21, 1, White);
        for (const auto& l : lab) if (l.row == hrM) s.text (l.row, l.col, l.t, Blue);
        auto v = [&] (int row, const std::string& t) { s.field (row, 27, 10, t, row == hrM ? Blue : White, -1, Align::Right); };
        v (7, sys.ctlCh ? std::to_string (sys.ctlCh) : "Off"); v (8, sys.ctlMode ? "Perf/Vol" : "Perf Only"); v (9, sys.thru ? "Thru" : "Out");
        v (11, std::to_string (sys.devId)); v (12, sys.exRx ? "On" : "Off"); v (13, sys.interval ? std::to_string (16 * sys.interval) : "All");
        s.text (16, 15, "\004", Cyan);                                                                         // sample symbol
        const bool hs = f == 246, have = sys.srcSmp >= 0 && sys.srcSmp < (int) mem().samples.size();
        const Col sc = hs ? Blue : White;
        s.text (16, 16, "[", sc); s.text (16, 20, "]", sc);
        if (have) { sampleNo (s, 16, 17, 3, sys.srcSmp + 1, sc); s.text (16, 21, mem().samples[(size_t) sys.srcSmp].name, sc); }
        else { s.text (16, 18, "--", sc); s.text (16, 21, "------Off-------", sc); }                              // guess: empty memory
        for (int e = 0; e < 8; ++e)
            for (int j = 0; j < 4; ++j)
            {
                const int id = 250 + e * 4 + j, col = (e < 4 ? 4 : 24) + 4 * j, row = 19 + e % 4;
                const bool h = f == id;
                s.field (row, col, 3, std::to_string (sys.eqCc[e][j]), h ? Blue : White, h ? White : -1, Align::Right);
            }
        if (sysDump) drawSysDump (s);
        return;
    }
    if (pageId == "SysSCSI")
    {
        struct L { int row, col; const char* t; };
        static const L lab[] = { { 7, 3, "S-760  Self SCSI ID" }, { 8, 3, "Initial Drive" }, { 9, 3, "Initial Volume" }, { 10, 3, "Boot    Drive" }, { 12, 3, "Fast Delete Mode" }, { 13, 3, "Overwrite Switch" }, { 14, 3, "CDP Driver Type" } };
        for (const auto& l : lab) bar (l.row, l.col, l.t);
        auto drv = [] (int d) { return d >= 8 ? std::string ("Floppy") : "SCSI:" + std::to_string (d); };
        val (7, std::to_string (sys.scsiId)); val (8, drv (sys.initDrive)); val (9, sys.initVol ? std::to_string (64 + sys.initVol) : "Off"); val (10, sys.bootDrive == 0 ? std::string ("Default") : sys.bootDrive == 1 ? std::string ("Floppy") : drv (sys.bootDrive - 2));
        val (12, sys.fastDel ? "On" : "Off"); val (13, sys.overwrite ? "On" : "Off"); val (14, sys.cdp ? std::to_string (sys.cdp) : std::string ("Off"));   // CDP Driver Type Off, 1-7 (manual OP-760-1)
        // SCSI Information box (layout of the photo of a real unit): the devices on SCSI ID 0-7 as the Disk menu sees them (HD / CD images of the Options),
        // "ME" = the S-760 itself at its Self SCSI ID, FDD = the floppy drive; an ID without a device: "------------" (GUESS, like the Select Drive list)
        const auto dl = driveList();
        for (int k = 0; k <= 7; ++k)
        {
            const int row = k < 4 ? 17 + k : 17 + k - 4, c0 = k < 4 ? 3 : 22;
            std::string tag, nm;
            if (k == sys.scsiId) { tag = "ME" + std::to_string (k); nm = " S-760 Self"; }
            else if (k <= 6 && k < (int) dl.size()) { tag = dl[(size_t) k].label.substr (0, 3); nm = dl[(size_t) k].label.size() > 4 ? dl[(size_t) k].label.substr (4) : std::string(); }
            else { tag = "ID" + std::to_string (k); nm = "------------"; }
            s.text (row, c0, tag, Cyan); s.text (row, c0 + 3, ":", Cyan); s.text (row, c0 + 4, nm.substr (0, 12), Cyan);
        }
        s.text (21, 22, "FDD", Cyan); s.text (21, 25, ":", Cyan); s.text (21, 26, "-FloppyDisk-", Cyan);
        if (diskCd >= 0 && diskCd <= 8)                                                      // dot at the drive that is active in the Disk menu (user: "die HD partition, die gerade im Disk-Menü aktiv ist")
        { const int rr = diskCd < 4 ? 17 + diskCd : diskCd < 7 ? 17 + diskCd - 4 : diskCd == 7 ? 20 : 21; s.text (rr, diskCd < 4 ? 2 : 21, "\xc2", Cyan); }       // ROM glyph 0xc2 = the round dot of the pull-down menus
        return;
    }
    if (pageId == "SysPRM")
    {
        struct L { int row, col; const char* t; };
        static const L lab[] = { { 7, 3, "Master -Frequency" }, { 8, 10, "-Tune" }, { 9, 10, "-Level" }, { 10, 3, "LCD Contrast" }, { 12, 3, "Output -Mode" }, { 13, 10, "-Assign" }, { 14, 3, "Digital Booster" },
                                 { 16, 3, "Time Display" }, { 17, 3, "Recover Function" }, { 18, 3, "Continuous Pan" }, { 19, 3, "Analog Input Monitor" } };
        for (const auto& l : lab) bar (l.row, l.col, l.t);
        static const char* fq[3] = { "48KHz", "44.1KHz", "32KHz" }, *om[4] = { "4st", "MIX", "1st+6outs", "8outs" }, *bo[4] = { "-6", "0", "+6", "+12" }, *oo[2] = { "Off", "On" };
        val (7, fq[sys.freq]); val (8, std::to_string (sys.tune) + "cent"); val (9, std::to_string (sys.level)); val (10, std::to_string (sys.lcd));
        val (12, om[sys.outMode]); val (14, bo[sys.booster]);
        s.text (13, 28, "C/D \223", hr == 13 ? Blue : White); s.field (13, 34, 3, sys.assign ? "C/D" : "A/B", hr == 13 ? Blue : White, -1, Align::Right);
        val (16, oo[sys.timeDisp]); val (17, oo[sys.recover]); val (18, oo[sys.contPan]); val (19, oo[sys.analogMon]);
        return;
    }
    bar (10, 5, "-Mode"); bar (14, 3, "Controller");
    for (int k = 0; k < 4; ++k)
        for (int r = 8; r <= 9; ++r)
        {
            const int id = (r == 8 ? 220 : 224) + k;
            const bool h = f == id;
            s.field (r, 16 + 6 * k, 3, r == 8 ? noteName (sys.pvNote[k]) : std::to_string (sys.pvVel[k]), h ? Blue : White, h ? White : -1, Align::Right);
        }
    val (10, sys.pvMode ? "Chord" : "Single");
    static const char* ct[3] = { "Panel+LCD", "Mouse+CRT", "RC100+CRT" };
    val (14, ct[sys.controller]);
}

// F3 Exec of System Volume ID: the selected Volume ID replaces the first three letters of the names (manual p.3-103); nothing marked: only the kind at the cursor
void Ui::sysVolIdExec()
{
    if (! memLoaded) return;
    auto& v = mem();
    const std::string id = (sys.vid.empty() ? v.id : sys.vid).substr (0, 3);
    int m = sys.vidMark; if (m == 0) m = 1 << std::max (0, std::min (4, sys.vidCur));
    auto setId = [&] (std::string& n) { if (n.size() >= 4 && n[3] == ':') n = id + n.substr (3); else if (! n.empty()) n = id + ":" + n; };
    if (m & 1) v.id = id;
    if (m & 2) for (auto& n : v.perfNames) setId (n);
    if (m & 4) for (auto& n : v.patchNames) setId (n);
    if (m & 8) for (auto& p : v.partials) setId (p.name);
    if (m & 16) for (auto& sm : v.samples) setId (sm.name);
}

void Ui::sysStartDump (int kind)
{
    sysDone = false; sysDump = kind; sysDumpMs = 0; sysDumpCnt = 0;
    if (kind == 3)                                                                       // MIDI sample dump: 120 data bytes = 40 words per packet (the photo counts 228 packets for a 0.3 s sample at 30 kHz)
    {
        if (sys.srcSmp < 0 || sys.srcSmp >= (int) mem().samples.size()) { sysDump = 0; return; }
        sysDumpTot = (int) ((mem().samples[(size_t) sys.srcSmp].words + 39) / 40);
    }
    else if (kind == 1) sysDumpTot = std::max (10, mem().nPerf * 4 + mem().nPatch * 4 + mem().nPartial * 2 + mem().nSample);      // guess: unit of the counter unknown
    else sysDumpTot = 1;
    // the real messages (MIDI Implementation): Volume = DT1 of the volume name and all records (the disk records split into nibbles, as VolumeSysex), Sample = MIDI Sample Dump
    // (header + 40-word packets, open loop: no handshake). The counter runs with the messages. System dump: no address table known -> nothing is sent (GUESS).
    sysQueue.clear(); sysSent = 0;
    const int dev = std::max (0, std::min (31, sys.devId - 1));
    if (kind == 1 && diskOk())
    {
        const auto img = sx::imageWithEdits (floppy, mem());
        if (img.size() >= 0x19000 + 0x30)
        {
            auto cnt = [&] (size_t at) { return (int) (img[at] | (img[at + 1] << 8)); };
            auto add = [&] (uint32_t addr, const sx::Bytes& w) { for (size_t p = 0; p < w.size(); p += sx::kMaxData) sysQueue.push_back (sx::buildDT1 (dev, addr + (uint32_t) p, w.data() + p, std::min<size_t> (sx::kMaxData, w.size() - p))); };
            add (sx::kVolume.base, sx::toWire (&img[0x180], 16));
            struct Job { const sx::Area* a; int n; };
            const Job jobs[] = { { &sx::kPerformance, std::min (64, cnt (0x108)) }, { &sx::kPatch, std::min (128, cnt (0x10a)) }, { &sx::kPartial, std::min (255, cnt (0x10c)) }, { &sx::kSample, std::min (512, cnt (0x10e)) } };
            for (auto& j : jobs)
                for (int i = 0; i < j.n; ++i)
                {
                    const size_t at = sx::diskRecordOffset (*j.a, i), n = sx::diskRecordSize (*j.a); if (at + n > img.size()) break;
                    add (sx::recAddr (*j.a, i), sx::toWire (&img[at], n));
                }
        }
    }
    if (kind == 3 && sys.srcSmp >= 0 && sys.srcSmp < (int) mem().samples.size())
    {
        const auto& sm = mem().samples[(size_t) sys.srcSmp];
        static const double kHz[8] = { 48000, 44100, 24000, 22050, 30000, 15000, 32000, 16000 };
        sx::sds::Header h; h.ch = dev; h.sample = sys.srcSmp; h.periodNs = sx::sds::periodFromRate (kHz[sm.fcode & 7]); h.length = (uint32_t) sm.pcm.size();
        h.susStart = (uint32_t) sm.susS; h.susEnd = (uint32_t) sm.susE; h.loopType = sm.loopMode == 1 ? 1 : sm.loopMode == 0 ? 0 : 0x7f;
        sysQueue.push_back (sx::sds::buildHeader (h));
        for (size_t p = 0, k = 0; p < sm.pcm.size(); p += 40, ++k) sysQueue.push_back (sx::sds::buildPacket (dev, (int) (k & 127), sm.pcm.data() + p, std::min<size_t> (40, sm.pcm.size() - p)));
    }
    if (! sysQueue.empty()) sysDumpTot = std::max (sysDumpTot, 1);
}

bool Ui::sysDumpTick (int ms)
{
    sysDumpMs += ms;
    const int step = sysDump == 1 ? 15 : sysDump == 3 ? 20 : 1500;
    bool ch = false;
    while (sysDumpMs >= step && sysDumpCnt < sysDumpTot)
    {
        sysDumpMs -= step; ++sysDumpCnt; ch = true;
        const size_t upTo = sysDumpTot > 0 ? sysQueue.size() * (size_t) sysDumpCnt / (size_t) sysDumpTot : sysQueue.size();     // the messages go out with the counter
        while (sysSent < upTo) { const auto& m = sysQueue[sysSent++]; emitMidi (m.data(), (int) m.size()); }
    }
    if (sysDumpCnt >= sysDumpTot) { while (sysSent < sysQueue.size()) { const auto& m = sysQueue[sysSent++]; emitMidi (m.data(), (int) m.size()); } sysQueue.clear(); sysSent = 0; sysDump = 0; sysDone = true; return true; }
    return ch;
}

// "Volume Dump" / "System Dump" / "Sample Dump": window with title bar and "Now Transmitting" (photos: x 107-519 resp. 138-487, rows 10 / 12)
void Ui::drawSysDump (Screen& s) const
{
    const bool sysD = sysDump == 2;
    const int x = sysD ? 138 : 107, w = sysD ? 349 : 412, y = 77, h = 38, c0 = sysD ? 10 : 8;
    blankCells (s, x, y, w, h);
    s.fill (x + 8, y + 4, w, h, Black);
    s.fill (x, y, w, h, Black); s.fill (x + 2, y + 1, w - 4, h - 2, White); s.fill (x + 6, y + 3, w - 12, h - 6, Black);
    s.dither (x + 8, y + 4, w - 16, h - 8, Black, Blue);
    s.fill (c0 * kCellW, 10 * kCellH, 13 * kCellW, kCellH, White);
    s.text (10, c0 + 1, sysDump == 1 ? "Volume Dump" : sysD ? "System Dump" : "Sample Dump", Black);
    s.text (12, c0, sysDump == 3 ? "Now Transmitting" : sysD ? "Now Transmitting..." : "Now Transmitting..", Yellow);
    if (! sysD) s.field (12, 28, 3, std::to_string (sysDumpCnt), White, -1, Align::Right);
}

int Ui::sliderAt (int x, int y) const
{
    if (pageId == "Sampling")
        return overlay == Overlay::None && ! selSample && ! ascii && ! svBusy() && sampSt == SampSt::Idle && smpType < 2 && x >= 94 && x < 544 && y >= 145 && y < 184 ? 109 : -1;
    if (pageId == "PatchControl")
    {
        if (! patchHave() || overlay != Overlay::None || selSample || ascii || x < 352 || x >= 624) return -1;
        const int r = y / kCellH;
        return r == 9 ? 21 : r == 11 ? 23 : r == 12 ? 24 : -1;
    }
    if (pageId == "PatchCommon")
    {
        if (! patchHave() || overlay != Overlay::None || selSample || ascii || x < 352 || x >= 624) return -1;
        const int r = y / kCellH;
        return r == 7 ? 0 : r == 8 ? 1 : r == 12 ? 5 : r == 13 ? 6 : r == 14 ? 7 : r >= 18 && r <= 22 ? 9 + (r - 18) : -1;
    }
    if (pageId == "PartialCommon" || pageId == "PartialLFO")
    {
        if (overlay != Overlay::None || selSample || ascii || x < 352 || x >= 624 || ! partHave()) return -1;
        const int r = y / kCellH;
        if (pageId == "PartialCommon") return r == 7 ? 40 : r == 8 ? 41 : r == 11 ? 43 : r == 12 ? 44 : -1;
        return r == 9 ? 51 : r == 10 ? 52 : r == 12 ? 53 : r == 13 ? 54 : r >= 16 && r <= 19 ? 56 + (r - 16) : -1;
    }
    if (! isEnvPage() || overlay != Overlay::None || selSample || ascii || x < 352 || x >= 624 || ! partHave() || curPartial >= (int) mem().partials.size()) return -1;
    const int r = y / kCellH;
    if (pageId == "PartialTVF") return r == 8 ? 1 : r == 9 ? 2 : r == 10 ? 3 : r == 13 ? 6 : -1;
    return r == 8 ? 1 : r == 9 ? 2 : r == 13 ? 4 : r == 14 ? 5 : r == 15 ? 6 : -1;
}

void Ui::stepPartial (int d)
{
    if (isPatchPage() || pageId == "PatchQS")
    {
        const int n = patchHave() ? (int) mem().patchInfo.size() : 0;
        if (n > 0) curPatch = std::max (0, std::min (n - 1, curPatch + d));
        return;
    }
    const int n = partOk() ? (int) mem().partials.size() : 0;
    if (pageId == "PartialQS") { curPartial = std::max (0, std::min (n, curPartial + d)); return; }          // one more: the new partial
    if (n > 0) curPartial = std::max (0, std::min (n - 1, curPartial + d));
}

// header of the Partial pages (TVF, TVA, Common, SMT, LFO): partial number and name (hover: inverted), Used
void Ui::drawPartHead (Screen& s, const DiskVolume::Partial* pa, int pi) const
{
    const auto& v = mem();
    const bool hov = onPartialName (mx, my);
    const Col tc = hov ? Black : Cyan, nc = hov ? Black : White;
    if (hov) s.cellFill (4, 0, 22, 1, White);
    s.text (4, 0, "\004", tc);
    const std::string num = std::to_string (pi + 1);
    s.text (4, 1, "[" + std::string (3 - std::min<size_t> (3, num.size()), ' ') + num + "]", hov ? tc : White); smpNumHover (s, num);       // photo: brackets and number white, only the document symbol is cyan
    s.text (4, 6, pa->name, nc);
    double sec = 0; int seen[4] = { -1, -1, -1, -1 };
    for (int k = 0; k < 4; ++k)
    {
        const int q = pa->smp[k]; bool dup = false;
        for (int j = 0; j < k; ++j) if (seen[j] == q) dup = true;
        seen[k] = q;
        if (q >= 0 && ! dup) sec += v.samples[(size_t) q].blocks * 0.1;      // Used = 0.1 s per block of the samples (photos: 34 blocks = 3,4sec, 10 = 1,0sec, 14 = 1,4sec)
    }
    const std::string us = timeStr (sec);
    s.text (5, 1, "Used:", Cyan); s.field (5, 6, 8, us + "sec", Cyan, -1, Align::Right);      // right aligned up to col 13 (photo "2,4sec"); 3-digit seconds no longer run into PG#
}

// slider of the Information column (same geometry as on the Patch pages, measured on photos): rail 360-616, unipolar 0..range or bipolar -range..range around 488
static void partSlider (Screen& s, int row, int x, int range, bool bip, Col line = Yellow, bool active = false)
{
    const int y = row * 8 + 1;
    const Col lc = active ? Red : line;                                                    // user: while the red marker is dragged the rail turns red
    s.fill (360, y, 256, 1, lc); s.fill (360, y, 2, 3, lc); s.fill (614, y, 2, 3, lc);
    int cx;
    if (bip) { x = std::max (-range, std::min (range, x)); cx = 488 + (int) std::lround (x * 126.0 / range); s.fill (486, y + 1, 2, 2, lc); }
    else { x = std::max (0, std::min (range, x)); cx = 362 + (int) std::lround (x * 254.0 / range); }
    cx = (cx - 2) & ~1; s.fill (cx, y + 3, 2, 1, Red); s.fill (cx - 2, y + 4, 6, 1, Red); s.fill (cx - 4, y + 5, 10, 1, Red);
}

static std::string panText (int p)
{
    if (p > 32) { static const char* sp[4] = { "Rnd", "Ky+", "Ky-", "Alt" }; return sp[std::min (3, p - 33)]; }
    return p < 0 ? "L" + std::to_string (-p) : p > 0 ? "R" + std::to_string (p) : "0";
}

// Partial Common / LFO: header, values right-aligned up to column 19 (the hovered row is inverted like on the Patch pages), sliders and value lists (photos of a real S-760)
void Ui::drawPartCommon (Screen& s) const
{
    const bool have = partHave();
    if (have) drawPartHead (s, &mem().partials[(size_t) std::max (0, std::min ((int) mem().partials.size() - 1, curPartial))], std::max (0, std::min ((int) mem().partials.size() - 1, curPartial)));
    drawKeyboard (s);
    if (! have) return;
    const auto& pa = mem().partials[(size_t) std::max (0, std::min ((int) mem().partials.size() - 1, curPartial))];
    static const char* outN[12] = { "A", "B", "C", "D", "1", "2", "3", "4", "5", "6", "7", "8" };
    static const char* lab[7] = { "Partial Level", "Panning", "Output Assign", "", "Coarse Tune", "Fine   Tune", "SMT Vel Ctrl" };
    const int f = envFieldAt (mx, my), hr = f >= 40 && f < 50 ? my / kCellH : -1;
    if (hr >= 7) { s.cellFill (hr, 1, 19, 1, White); s.text (hr, 1, lab[hr - 7], Blue); }
    auto val = [&] (int row, const std::string& t) { if (row == hr) s.field (row, 15, 5, t, Blue, -1, Align::Right); else s.field (row, 14, 6, t, White, -1, Align::Right); };
    val (7, std::to_string (pa.level)); val (8, panText (pa.pan)); val (9, outN[std::max (0, std::min (11, pa.outA))]);
    val (11, std::to_string (pa.coarse)); val (12, std::to_string (pa.fine)); val (13, pa.smtVel ? "On" : "Off");
    s.textPx (21 * kCellW, 9 * kCellH, "[A~D,1~8]", Cyan, kCellW);                          // photo (the OS skeleton has no text there)
    auto sl = [&] (int r, int x, int rg, bool bp) { partSlider (s, r, x, rg, bp, Yellow, sliderDrag >= 0 && sliderAt (400, r * 8 + 2) == sliderDrag); };
    sl (7, pa.level, 127, false); sl (8, pa.pan, 32, true); sl (11, pa.coarse, 48, true); sl (12, pa.fine, 50, true);
}

void Ui::drawPartLfo (Screen& s) const
{
    const bool have = partHave();
    if (! have) return;
    const int pi = std::max (0, std::min ((int) mem().partials.size() - 1, curPartial));
    const auto& pa = mem().partials[(size_t) pi];
    drawPartHead (s, &pa, pi);
    static const char* lab[13] = { "Waveform", "", "Rate", "    -Detune", "", "Delay", "    -Key Follow", "Key Sync", "", "Pitch Depth", "TVF   Depth", "TVA   Depth", "PAN   Depth" };
    static const char* wv[8] = { "Sin", "Tri", "SwUP", "SwDW", "Squ", "Rnd", "B.UP", "B.DW" };
    const int f = envFieldAt (mx, my), hr = f >= 50 && f < 60 ? my / kCellH : -1;
    if (hr >= 7) { s.cellFill (hr, 1, 19, 1, White); s.text (hr, 1, lab[hr - 7], Blue); }
    auto val = [&] (int row, const std::string& t) { if (row == hr) s.field (row, 15, 5, t, Blue, -1, Align::Right); else s.field (row, 14, 6, t, White, -1, Align::Right); };
    val (7, wv[std::max (0, std::min (7, pa.lfoWave))]); val (9, std::to_string (pa.lfoRate)); val (10, std::to_string (pa.lfoDetune));
    val (12, std::to_string (pa.lfoDelay)); val (13, std::to_string (pa.lfoKF)); val (14, pa.lfoSync ? "On" : "Off");
    val (16, std::to_string (pa.lfoPitch)); val (17, std::to_string (pa.lfoTvf)); val (18, std::to_string (pa.lfoTva)); val (19, std::to_string (pa.lfoPan));
    auto sl = [&] (int r, int x, int rg, bool bp) { partSlider (s, r, x, rg, bp, Yellow, sliderDrag >= 0 && sliderAt (400, r * 8 + 2) == sliderDrag); };
    sl (9, pa.lfoRate, 127, false); sl (10, pa.lfoDetune, 127, false); sl (12, pa.lfoDelay, 127, false); sl (13, pa.lfoKF, 63, false);
    for (int r = 16; r < 20; ++r) sl (r, r == 16 ? pa.lfoPitch : r == 17 ? pa.lfoTvf : r == 18 ? pa.lfoTva : pa.lfoPan, 63, true);
}

// Partial SMT: four sample slots (number + name, K.F / C.T / F.T), mix table (Pan, Lev, Vel.L/H, Fade.L/H) and the velocity graph (photo of a real S-760)
void Ui::drawPartSmt (Screen& s) const
{
    const bool have = partHave();
    if (! have) return;
    const int pi = std::max (0, std::min ((int) mem().partials.size() - 1, curPartial));
    const auto& pa = mem().partials[(size_t) pi];
    const auto& v = mem();
    drawPartHead (s, &pa, pi);
    const int f = envFieldAt (mx, my);
    auto fld = [&] (int row, int col, int w, int id, const std::string& t)
    {
        const bool h = f == id && id >= 0;
        s.field (row, col, w, t, h ? Black : White, h ? White : -1, Align::Right);
    };
    for (int k = 0; k < 4; ++k)
    {
        const int r = 8 + k, q = pa.smp[k];
        s.text (r, 0, "\004", Cyan);
        if (k % 2 == 0) s.text (r, 1, "*", Cyan);
        const bool hn = f == 96 + k;                                                           // photo: the hovered name is a white bar (columns 6-24) with dark text
        if (hn) s.cellFill (r, 6, 19, 1, White);
        const Col nc = hn ? Black : White;
        if (q >= 0 && q < (int) v.samples.size()) { sampleNo (s, r, 6, 3, q + 1, nc); s.text (r, 9, v.samples[(size_t) q].name, nc); }
        else { s.text (r, 6, "--", nc); s.text (r, 9, "------Off-------", nc); }
        const int kf = pa.kf[k];
        fld (r, 27, 4, 60 + k, kf == 8 ? "Norm" : kf == 0 ? "Off" : std::to_string (kf) + "/8");
        const int tn = pa.tune[k];
        fld (r, 32, 3, 64 + k, std::to_string ((tn - (tn % 100)) / 100)); fld (r, 36, 3, 68 + k, std::to_string (tn % 100));
        const int r2 = 14 + k;
        fld (r2, 6, 3, 72 + k, panText (pa.slotPan[k])); fld (r2, 10, 3, 76 + k, std::to_string (pa.slotLevel[k])); fld (r2, 16, 3, 80 + k, std::to_string (pa.velLo[k]));
        fld (r2, 22, 3, 84 + k, std::to_string (pa.velHi[k])); fld (r2, 29, 3, 88 + k, std::to_string (pa.fadeL[k])); fld (r2, 36, 3, 92 + k, std::to_string (pa.fadeH[k]));
    }
    s.fill (176, 152, 288, 40, Black);                                                      // velocity graph (photos): one line per slot, 2 px per velocity step, rows 165 / 170 / 175 / 180
    for (int k = 0; k < 4; ++k)
    {
        const int y = 165 + 5 * k, a = 192 + (pa.velLo[k] - 1) * 2, b = 192 + pa.velHi[k] * 2;
        const bool sel = f >= 60 && f % 4 == k;                                             // slot under the pointer: red (guess: any field of the slot)
        const Col c = sel ? Red : Cyan;
        if (pa.smp[k] < 0) { for (int x = a; x < b; x += 4) s.fill (x, y, 2, 1, c); continue; }          // empty slot: dotted
        const int fl = std::min (pa.fadeL[k], pa.velHi[k] - pa.velLo[k]) * 2, fh = std::min (pa.fadeH[k], pa.velHi[k] - pa.velLo[k]) * 2;
        const int m0 = std::min (b, a + fl), m1 = std::max (m0, b - fh);                  // full level between, fades as two thin lines (top and bottom edge)
        s.fill (m0, y - 1, m1 - m0, 3, c);
        s.fill (a, y - 1, m0 - a, 1, c); s.fill (a, y + 1, m0 - a, 1, c);
        s.fill (m1, y - 1, b - m1, 1, c); s.fill (m1, y + 1, b - m1, 1, c);
    }
    if (lastVel > 0)                                                                         // arrow at the velocity of the last played note (photo; 10 px wide, 3 rows)
    {
        const int cx = 192 + (std::min (127, lastVel) - 1) * 2 + 1;
        s.fill (cx - 5, 160, 10, 1, Yellow); s.fill (cx - 3, 161, 6, 1, Yellow); s.fill (cx - 1, 162, 2, 1, Yellow);
    }
}

// Partial TVF / TVA: header (partial number + name, Used), values, sliders, envelope table and graph (measured on photos of a real S-760: graph box x 208-623, y 152-191,
// level 0 at y 188, level 127 at y 157, time 0.68 px per unit, sustain 16 px, point squares 6x3, vertical strokes 2 px wide, horizontal 1 row).  The other envelope is drawn in blue behind.
void Ui::drawEnvPage (Screen& s) const
{
    const bool tvf = pageId == "PartialTVF";
    s.fill (208, 152, 416, 40, Black);
    const bool have = partHave();
    const DiskVolume::Partial* pa = nullptr;
    int pi = 0;
    if (have) { const auto& v = mem(); pi = std::max (0, std::min ((int) v.partials.size() - 1, curPartial)); pa = &v.partials[(size_t) pi]; }
    static const DiskVolume::Partial kBlank = [] { DiskVolume::Partial b; b.tvaCurve = 2; b.tvfCurve = 2; b.tvfDepth = 63;       // captures 14.12. 11:20 / 11:21: a new (empty) partial
        const int tT[4] = { 1, 10, 10, 10 }, fT[4] = { 0, 10, 10, 0 }; for (int k = 0; k < 4; ++k) { b.tvaT[k] = tT[k]; b.tvfT[k] = fT[k]; } return b; } ();
    bool blank = false;
    if (partOk() && (! have || curPartial >= (int) mem().partials.size())) { pa = &kBlank; pi = std::max (0, curPartial); blank = true; }   // the partial after the last one (new, all defaults)
    const int base = 188, x0 = 233;
    s.fill (x0, 154, 2, base - 153, Yellow); s.fill (x0, base, 377, 1, Yellow);              // axis and level 0
    if (pa)
    {
        drawPartHead (s, pa, pi);
        if (blank) { s.cellFill (4, 6, 16, 1, Blue); s.text (4, 6, "-", White); s.text (4, 9, ":", White); s.field (4, 20, 2, std::to_string (pi + 1), White, -1, Align::Right); }   // capture: "-   :" and the number at cols 20-21 (meaning unknown)
        auto val = [&] (int row, int col0, int w, const std::string& t) { s.field (row, col0, w, t, White, -1, Align::Right); };
        auto num3 = [&] (int row, int col0, int w, int x) { val (row, col0, w, std::to_string (x)); };
        auto slider = [&] (int row, int x, bool bip) { partSlider (s, row, x, bip ? 63 : 127, bip, Yellow, sliderDrag >= 0 && sliderAt (400, row * 8 + 2) == sliderDrag); };
        if (tvf)
        {
            static const char* md[4] = { "Off", "LPF", "BPF", "HPF" };
            val (7, 14, 6, md[std::max (0, std::min (3, pa->tvfMode + 1))]);
            num3 (8, 14, 6, pa->tvfCut); num3 (9, 14, 6, pa->tvfRes); num3 (10, 14, 6, pa->tvfCutKF);
            val (11, 14, 6, noteName (pa->tvfKfPt)); num3 (12, 14, 6, pa->tvfCurve); num3 (13, 14, 6, pa->tvfCurveSens);
            num3 (15, 14, 6, pa->tvfDepth); num3 (16, 14, 6, pa->tvfVel); num3 (17, 14, 6, pa->tvfPitch);
            num3 (15, 33, 6, pa->tvfTimeVel); num3 (16, 33, 6, pa->tvfKeyF); num3 (17, 33, 6, pa->tvfRVel);
            slider (8, pa->tvfCut, false); slider (9, pa->tvfRes, false); slider (10, pa->tvfCutKF, true); slider (13, pa->tvfCurveSens, true);
        }
        else
        {
            num3 (7, 14, 6, pa->tvaCurve); num3 (8, 14, 6, pa->tvaCurveSens); num3 (9, 14, 6, pa->tvaLevelKF); val (10, 14, 6, noteName (pa->tvaKfPt));
            num3 (13, 14, 6, pa->tvaTimeVel); num3 (14, 14, 6, pa->tvaKeyF); num3 (15, 14, 6, pa->tvaRVel);
            slider (8, pa->tvaCurveSens, true); slider (9, pa->tvaLevelKF, true);
            slider (13, pa->tvaTimeVel, true); slider (14, pa->tvaKeyF, true); slider (15, pa->tvaRVel, true);
        }
        const int* L = tvf ? pa->tvfL : pa->tvaL; const int* T = tvf ? pa->tvfT : pa->tvaT;
        for (int k = 0; k < 4; ++k)
        {
            num3 (20 + k, 4, 3, T[k]);
            if (! tvf && k == 3) s.field (20 + k, 9, 3, "---", Cyan, -1, Align::Right);
            else num3 (20 + k, 9, 3, k < 3 ? L[k + 1] : L[0]);
        }
        {                                                                    // mouse-over (user 17.12.: there was none): the row bar as Partial Common (cols 1-19); TVF Time column right: cols 21-38, envelope table: the value cell (photos 17.12. 16:27 / 16:28)
            const int f = blank ? -1 : envFieldAt (mx, my), hr = my / kCellH;
            if (f >= 0 && f < 10) s.lit (hr, 1, 19);
            else if (f >= 10 && f < 20) s.lit (hr, 21, 18);
            else if (f >= 20 && f < 30) s.lit (hr, 4, 3);
            else if (f >= 30 && f < 40) s.lit (hr, 9, 3);
        }
        // graph
        struct Pt { int x, y; };
        auto ly = [&] (int lv) { return base - (int) std::lround (lv * 31.0 / 127.0); };
        auto path = [&] (const int* l, const int* t, Pt p[6])
        {
            p[0] = { x0, ly (l[0]) }; double x = x0;
            for (int k = 0; k < 3; ++k) { x += t[k] * 0.68; p[k + 1] = { (int) std::lround (x), ly (l[k + 1]) }; }
            p[4] = { p[3].x + 16, p[3].y };
            p[5] = { p[4].x + (int) std::lround (t[3] * 0.68), ly (l[0]) };
        };
        auto line = [&] (Pt a, Pt b, Col c)
        {
            auto cl = [&] (Pt q) { return Pt { std::min (621, q.x), q.y }; };
            a = cl (a); b = cl (b);
            if (a.x == b.x) { s.fill (a.x, std::min (a.y, b.y), 2, std::abs (a.y - b.y) + 1, c); return; }
            if (a.y == b.y) { s.fill (std::min (a.x, b.x), a.y, std::abs (a.x - b.x) + 1, 1, c); return; }
            a.x /= 2; b.x /= 2;                                                                 // Bresenham on the screen pixels (2 logical columns each)
            int dx = std::abs (b.x - a.x), dy = -std::abs (b.y - a.y), sx = a.x < b.x ? 1 : -1, sy = a.y < b.y ? 1 : -1, e = dx + dy;
            for (;;)
            {
                s.fill (a.x * 2, a.y, 2, 1, c);
                if (a.x == b.x && a.y == b.y) break;
                const int e2 = 2 * e;
                if (e2 >= dy) { e += dy; a.x += sx; }
                if (e2 <= dx) { e += dx; a.y += sy; }
            }
        };
        Pt o[6], m[6];
        path (tvf ? pa->tvaL : pa->tvfL, tvf ? pa->tvaT : pa->tvfT, o);
        for (int k = 0; k < 5; ++k) line (o[k], o[k + 1], Blue);                              // the other envelope, dark
        path (L, T, m);
        for (int k = 0; k < 5; ++k) line (m[k], m[k + 1], k == 3 ? Green : White);
        s.fill (m[4].x, base - 8, 2, 9, Green);                                               // key-off mark
        const int sq[5] = { 0, 1, 2, 3, 5 };
        for (int k : sq) s.fill (std::min (619, m[k].x) - 2, m[k].y - 1, 6, 3, Cyan);
    }
    if (onEnvGraph (mx, my)) s.frame (208, 152, 416, 40, Magenta);
}

double Ui::freeSec() const
{
    const bool have = partOk();
    return (memLoaded ? ldIntSec : std::max (0.0, 363.8 - (have ? mem().usedSec : 0.0))) + tsFreed;
}

// Partial Quick Sampling (layout measured on a screenshot of a real S-760, empty partial = all dashes)
// Performance Quick Sampling (layout measured on a photo of the real unit; texts and frames come from the OS record "Perform Q-Sampling")
// ---- Sampling Loop (F4 Loop of Performance Q-Sampling) -------------------------------------------------------------------------
static const char* kLoopModes[7] = { "Forward", "Fwd+R", "OneShot", "Fwd+One", "Alt", "RevOne", "Rev" };      // order of the manual (Advanced Operation p.3-48); code = position in this list (Forward 0 and OneShot 2 are known)
// Zoom X (captures 10.12. 10:37-10:38, sample 7, correlated with the data): words per column 1 / 3 / 6 / 13 for the levels 1-4 (13 and 6 and 3 measured exactly, 1 follows from the earlier captures), Max = whole sample; the X field shows the same symbol at every level
// enlarged view: words per column (271 columns). Zoom X 1 = 4 (capture); the others scale with the zoom window, Max = whole sample.   GUESS 10.12.: scaling
static long lsStride (long words, int zx, int cols) { return zx >= 4 ? std::max (1L, (words + cols - 1) / cols) : kZoomStr[std::max (0, zx)]; }

bool Ui::qlOver (int x, int y) const { return y >= 112 && y < 153 && x >= 30 && x < 496; }

long Ui::qlWinOf (long words) const { return qlFit() ? std::max (1L, qlAb - qlAa) : qlZx >= 4 ? words : std::min (words, 213L * kZoomStr[qlZx]); }      // symbol state = 1 word per column (captures 10.12. 09:40/09:41, no marked area)
long Ui::qlFrom (const DiskVolume::Smp& sm) const
{
    const long words = std::max (1L, sm.words);
    return qlZoomed ? std::max (0L, std::min (words - 1, qlWinStart)) : qlHas ? qlAa : qlZx >= 4 ? 0 : qlVal (sm, qlSel);                                                              // captures 10.12.: without a marked area the window starts at the selected point (green line at the left edge)
}
void Ui::qlHoverTime()
{
    const int q = loopSample();
    if (q < 0 || qlGraph != 0 || qlZone (mx, my) != 5) return;
    const auto& sm = mem().samples[(size_t) q];
    const long words = std::max (1L, sm.words), win = qlWinOf (words);
    qlTime = qlFrom (sm) + (long) ((long long) std::max (0, std::min (426, mx - 47)) * win / 427);
}
int Ui::qlZone (int x, int y) const
{
    if (lsWide) return -1;
    { const QlZ* t = qlZt (qsLoop); for (int i = 9; i >= 0; --i) if (x >= t[i].x && x < t[i].x + t[i].w && y >= t[i].y && y < t[i].y + t[i].h) return i; }
    return -1;
}

int Ui::qlField (int x, int y) const
{
    if (lsWide) return -1;                                                              // enlarged view: the parameter fields are hidden
    const int r = y / kCellH, c = x / kCellW;
    if (r >= 7 && r <= 11)
    {
        if (c >= 13 && c < 19) return r - 7;
        if (c == 0 && r >= 8) return 40 + r - 7;
        if (c >= 2 && c < 7 && r == 7) return 30;
        if (c == 1) return 70 + r - 7;                                                  // arrow (photo 09.12.: frame, "Set/Sel")
        if (c >= 2 && c < 13 && ! (r == 7 && c >= 7)) return 50 + r - 7;            // capture 09.12. 16:00: on the Start row only the label text (columns 2-6, id 30) reacts - no white bar to the right of it
        if (c >= 22 && c < 39) return 10 + (r - 7);                                    // right half: label AND value (photo 09.12.: the whole bar is lit)
    }
    if (r == 16 && c >= 32 && c < 39) return 25;                                     // [Fast]/[Norml] field columns 33-37, lit like Point (captures 15.31, 09.12.)
    if (r >= 17 && r <= 20 && c >= 32 && c < 39) return 20 + (r - 17);
    if (! qsLoop && r == 13) { if (c >= 2 && c < 19) return 60; if (c >= 22 && c < 39) return 61; }          // photos 16:02: the label "Length" is part of the field (bar cols 2-14 / 22-34, click = Dec/Inc)          // Loop / Release Loop Smoothing Length
    return -1;
}

// Digit groups of long values (Start, Loop ... End, Fine, Smoothing Length): the pointer picks a pair of digits from the right (66, 20, 1 of 12066),
// a click changes the value by that group's weight (1, 100, 10000).  Short values (up to 2 digits) are one field.

bool Ui::qlGroup (int id, int x, int& col0, int& n, long& step) const
{
    const bool left = (id >= 0 && id <= 4) || id == 60, right = id == 11 || id == 13 || id == 61;
    if (! left && ! right) return false;
    if ((id == 60 && x < 15 * kCellW) || (id == 61 && x < 35 * kCellW)) return false;                    // pointer on the label "Length": the whole value, step 1
    if (right && id < 60 && x < 32 * kCellW) return false;                    // pointer on the label of a right row: the whole row, no digit pair
    const int q = loopSample(); if (q < 0) return false;
    const auto& sm = mem().samples[(size_t) q];
    const long v = id <= 4 ? qlVal (sm, id) : id == 11 ? sm.lpFine : id == 13 ? sm.rlFine : id == 60 ? sm.loopSm : sm.relSm;
    const int nd = (int) std::to_string (v).size();
    const int last = left ? 18 : 38;                                          // column of the last digit (the field is right aligned)
    if (nd <= 2 && (id == 11 || id == 13)) return false;
    {   // user 14.12. 09:49: every pair of the field can be chosen, also above the number (blank, lit white): left cols 13-18 (Length 15-18), right 33-38 (Length 35-38)
        const int maxD = id == 60 || id == 61 ? 4 : 6;
        const int i = std::max (0, std::min (maxD - 1, last - x / kCellW)), g = i / 2;
        col0 = last - (g * 2 + 1); n = 2; step = 1; for (int k = 0; k < g; ++k) step *= 100; return true;
    }       // photo 09.12.: a short value (0) also lights a pair (columns 17-18)       // GUESS 09.12.: pair 17-18 seen only for Start 0; for the other short values and for the right-hand Smoothing Length (37-38) assumed
    const int i = std::max (0, std::min (nd - 1, last - x / kCellW));         // digit counted from the right
    const int g = i / 2;
    col0 = last - (g * 2 + 1); n = 2;                                         // photo 09.12.: also the leading single digit lights a pair (the blank cell on its left)
    step = 1; for (int k = 0; k < g; ++k) step *= 100;
    return true;
}

bool Ui::qlEdit (int id, int dir, long step)
{
    if (id >= 51 && id <= 54) id -= 50;                                       // label of Loop / End / R-Loop / End: Dec/Inc of that value (status Dec/Inc on the capture 14.35; arrow = Set/Sel selects)
    dir = (int) std::max<long> (-1000000, std::min<long> (1000000, (long) dir * step));
    const int q = loopSample();
    if (q < 0) return false;
    if (qlStereo && stereoPartner (q) < 0 && ((id >= 0 && id <= 4) || (id >= 10 && id <= 14) || id == 30 || (id >= 40 && id <= 44) || id == 60 || id == 61)) return true;       // manual p.3-49: a mono sample without -L/-R cannot be edited in Stereo mode
    if (id == 25) { qlNorm = ! qlNorm; return true; }                                    // [Fast] <-> [Norml] (captures 09.12.: two values; the effect on the display is not known - GUESS: only the text changes)
    auto& sm = mem().samples[(size_t) q];
    const long last = std::max (0L, sm.words - 1);
    if (sm.relE < 0) sm.relE = last;
    auto ref = [&] (int i) -> long& { return i == 0 ? sm.startW : i == 1 ? sm.susS : i == 2 ? sm.susE : i == 3 ? sm.relS : sm.relE; };
    bool snd = true;
    if (id >= 0 && id <= 4)
    {
        qlSel = id;
        const long v = ref (id);
        long lo = 0, hi = last;
        if (id == 0) hi = qlStLp ? sm.susE : sm.susS;
        else if (id == 1) { lo = qlStLp ? 0 : sm.startW; hi = sm.susE; }
        else if (id == 2) lo = sm.susS;
        else if (id == 3) hi = sm.relE;
        else lo = sm.relS;
        const long nv = std::max (lo, std::min (hi, v + dir));
        const long d = nv - v;
        if (d == 0) return true;
        if (qlLock && (id == 1 || id == 3))                                   // L.Lock: the whole loop moves, its length stays
        {
            long& a = ref (id); long& b = ref (id + 1);
            if (b + d > last || a + d < 0) return true;
            a += d; b += d;
        }
        else
        {
            ref (id) = nv;
            if (qlStLp && id == 0) sm.susS = nv;
            if (qlStLp && id == 1) sm.startW = nv;
        }
    }
    else if (id == 10) sm.loopMode = std::max (0, std::min (6, sm.loopMode + dir));
    else if (id == 11) sm.lpFine = std::max (0, std::min (255, sm.lpFine + dir));
    else if (id == 12) sm.lpTune = std::max (-50, std::min (50, sm.lpTune + dir));
    else if (id == 13) sm.rlFine = std::max (0, std::min (255, sm.rlFine + dir));
    else if (id == 14) sm.rlTune = std::max (-50, std::min (50, sm.rlTune + dir));
    else if (id == 20) { qlGraph = (qlGraph + dir + 3) % 3; snd = false; }
    else if (id == 21)                                                                                   // Dec: zoom in (smaller level number), Inc: zoom out; the window keeps its left edge, only the right side changes
    {
        const int q = loopSample();
        int nz = std::max (0, std::min (4, qlZx + dir));
        if (q >= 0 && qlFit())                                                                       // a marked area is shown: the level follows from its length (user 10.12.: zoom must work with an area as well)
        {
            const long words = std::max (1L, mem().samples[(size_t) q].words); const int cols = lsWide ? 271 : 213;
            const long cur = std::max (1L, qlAb - qlAa);
            nz = qlZx;
            if (dir < 0) { for (int k = 3; k >= 0; --k) if ((long) cols * kZoomStr[k] < cur) { nz = k; break; } }          // zoom in: the next smaller window
            else { nz = 4; for (int k = 0; k < 4; ++k) if ((long) cols * kZoomStr[k] > cur) { nz = k; break; } (void) words; }   // zoom out: the next larger window
            if (dir < 0 && nz == qlZx && (long) cols * kZoomStr[0] >= cur) nz = -1;                  // already finer than level 1: nothing to do
        }
        if (nz >= 0 && q >= 0 && (nz != qlZx || qlFit()))
        {
            const auto& sm = mem().samples[(size_t) q]; const long words = std::max (1L, sm.words); const int cols = lsWide ? 271 : 213;
            auto winFor = [&] (int zx, bool fit) { return fit ? std::max (1L, qlAb - qlAa) : zx >= 4 ? words : std::min (words, (long) cols * kZoomStr[zx]); };
            const long from0 = qlFrom (sm), win0 = winFor (qlZx, qlFit()), win1 = winFor (nz, false);
            const long nf = from0;                                                                            // user 10.12. 11:48: zoom keeps the window's LEFT edge, only the right side grows / shrinks (red line may leave the view)
            (void) win0; (void) win1;
            qlWinStart = nz >= 4 ? 0 : std::max (0L, std::min (words - 1, nf)); qlZoomed = true;                  // Max shows the whole wave
        }
        if (nz >= 0) qlZx = nz;
        snd = false;
    }   // Inc: zoom out, Dec: zoom in; a marked area is dropped
    else if (id == 22) { qlZy = std::max (0, std::min (5, qlZy + dir)); snd = false; }
    else if (id == 23) { if (! qlNorm) qlMoveL = qlMoveL ? 0 : 1; snd = false; }                    // L only with [Fast] (Time Stretch captures 12.12., Loop capture 10.12. Norm: "L:---"; Rule 4)
    else if (id == 30) { qlStLp = ! qlStLp; if (qlStLp) sm.susS = sm.startW; }
    else if (id >= 40 && id <= 44)                                           // "*": search the next / previous zero crossing (rising) from the point (the real unit searches loop points; guess)
    {
        const int i = id - 40; qlSel = i;
        long v = ref (i); const long n = (long) sm.pcm.size();
        if (n > 2)
        {
            long p = std::max (1L, std::min (n - 2, v + dir));
            while (p > 1 && p < n - 2 && ! (sm.pcm[(size_t) p - 1] < 0 && sm.pcm[(size_t) p] >= 0)) p += dir;
            ref (i) = std::max (0L, std::min (last, p));
        }
    }
    else if (id == 60 || id == 61)                                          // smoothing length (captures 09.12. 16:10 / 16:11)
    {
        // GUESS 09.12.: range 1..(loop length - 4), clamped, NO wrap. User: value 3271 -> 1 was a manual change, so the wrap theory is dropped. Rightclick effect unknown -> ignored (TODO 9b).
        const long len = id == 60 ? sm.susE - sm.susS : sm.relE - sm.relS, top = std::max (1L, len - 4);
        int& v = id == 60 ? sm.loopSm : sm.relSm;
        v = (int) std::max (1L, std::min (top, (long) v + (long) dir));
        snd = false;
    }
    else if ((id >= 50 && id <= 54) || (id >= 70 && id <= 74)) { qlSel = id >= 70 ? id - 70 : id - 50; snd = false; }       // GUESS 09.12.: a click on arrow / label selects the point - the real function of Set/Sel is not known
    else return false;
    if (qlStereo && ((id >= 0 && id <= 4) || (id >= 10 && id <= 14) || id == 30 || id == 60 || id == 61))      // Stereo edit mode (manual Advanced p.3-49): the -L / -R partner gets the same values
    {
        const int pq = stereoPartner (q);
        if (pq >= 0) { auto& pm = mem().samples[(size_t) pq]; pm.startW = sm.startW; pm.susS = sm.susS; pm.susE = sm.susE; pm.relS = sm.relS; pm.relE = sm.relE; pm.loopMode = sm.loopMode; pm.lpFine = sm.lpFine; pm.lpTune = sm.lpTune; pm.rlFine = sm.rlFine; pm.rlTune = sm.rlTune; pm.loopSm = sm.loopSm; pm.relSm = sm.relSm; }
    }
    if (snd && onSound && ! qlQuiet) onSound (std::make_shared<const DiskVolume> (mem()));
    return true;
}

long Ui::lsWideStripPos (const DiskVolume::Smp& sm, int x) const          // enlarged view: strip column -> word position (294.1 columns for the whole sample, like the Search screen)
{
    const double spc = (double) std::max (1L, sm.blocks * 4608L) / 294.1;
    return std::max (0L, std::min (sm.words - 1, (long) (((x - 32) / 2) * spc)));
}

bool Ui::lsWideDown (int x, int y, int dir, int k)
{
    if (k == 4) { lsWide = false; return true; }                                                      // F5 Param
    if (k == 0) { lsStereoToggle(); return true; }                                                      // F1 Stereo/Mono
    const int q = loopSample(); if (q < 0) return true;
    const auto& sm = mem().samples[(size_t) q];
    const long n = std::max (1L, sm.words);
    if (y >= 40 && y < 48 && x >= 6 * 16 && x < 14 * 16) { qlEdit (10, dir < 0 ? -1 : 1, 1); return true; }          // Mode field (user 10.12.: must work in the enlarged view too)
    { int sd = 0; if (scrollAt (x, y, sd)) { scrollDown (sd, dir); return true; } }
    if (dir < 0 && x >= 10 && x < 28 && y >= 78 && y < 102) { plStart (12, x, y); return true; }       // enlarged view: left box beside the strip = red (play from Start)
    if (dir < 0 && x >= 10 && x < 28 && y >= 119 && y < 182) { plStart (13, x, y); return true; }      // left box beside the detail = green (marked area)
    if (dir < 0 && x >= 46 && x < 592 && y >= 113 && y < 118) { plStart (11, x, y); return true; }     // bar above the detail = green
    if (lsWField (x, y) == 100) { qlEdit (qlSel, dir < 0 ? -1 : 1, 1); return true; }                 // value of the selected point: Dec / Inc like the value fields of the normal page
    if (y >= 104 && y < 112)                                                                          // [St SL Ls Ed Rs Re]: left = point := current point, right = current point := point (manual p.4-6)
    {
        static const int pc[6] = { 2, 5, 8, 11, 14, 17 };
        for (int i = 0; i < 6; ++i)
            if (x >= pc[i] * 16 && x < (pc[i] + 2) * 16)
            {
                qlStLp = i == 1; qlSel = i == 0 || i == 1 ? 0 : i - 1;                                  // confirmed by the user 10.12.: a click on a point label also selects the point
                if (dir > 0) { qlTime = qlVal (mem().samples[(size_t) q], qlSel); }
                else if (qlTime >= 0) qlMoveTo (std::max (0L, std::min (n - 1, qlTime)));
                return true;
            }
        return true;
    }
    if (y >= 119 && y < 182 && x >= 48 && x < 590)                                                    // graphic C: left = current point, right = edit point goes there (manual p.4-8)
    {
        const long stride = qlFit() ? std::max (1L, (qlAb - qlAa + 270) / 271) : lsStride (n, qlZx, 271), selPos = qlVal (sm, qlSel), from = qlFrom (sm);
        const long pos = std::max (0L, std::min (n - 1, from + ((x - 48) / 2) * stride));
        if (dir > 0) qlMoveTo (pos); else qlTime = pos;
        return true;
    }
    if (y >= 78 && y < 102 && x >= 32 && x < 610)                                                     // graphic B strip: left = current point, hold right + drag = area for graphic C (manual p.4-7)
    {
        const long p = lsWideStripPos (sm, x);
        if (dir > 0) { qlAnc = qlDa = qlDb = p; qlDrag = true; } else qlTime = p;
        return true;
    }
    if (y >= 184 && y < 192)                                                                          // bottom row: same fields as the right panel of the normal page
    {
        int id = -1;
        if (x >= 1 * 16 && x < 8 * 16) id = 20; else if (x >= 14 * 16 && x < 19 * 16) id = 21; else if (x >= 20 * 16 && x < 25 * 16) id = 22;
        else if (x >= 26 * 16 && x < 31 * 16) id = 23; else if (x >= 32 * 16 && x < 39 * 16) id = 25;
        if (id >= 0) qlEdit (id, dir, 1);
        return true;
    }
    return true;
}

int Ui::plEnd() const { return 0; }

// scroll switches left / right of graphic C (manual OP-760-1 p.4-9): left button = move left, right button = move right.
// Point: the displayed area scrolls; Loop / R-Loop: the selected point moves.  GUESS 10.12.: step = 1/8 of the displayed area per click.
bool Ui::scrollAt (int x, int y, int& side) const
{
    if (tsLike())                                                                                    // Time Stretch Param: the same two move boxes beside the detail as on the Loop page (user 12.12.)
    {
        long w0 = 0, wst = 1;
        if (overlay != Overlay::None || tsSt != 0 || loopSample() < 0 || ! tsDetWin (w0, wst)) return false;
        if (tsSearch) { if (y < 118 || y >= 183) return false; if (x >= 30 && x < 45) { side = 0; return true; } if (x >= 594 && x < 612) { side = 1; return true; } return false; }      // enlarged view
        if (y < 158 || y >= 191) return false;
        if (x >= 30 && x < 46) { side = 0; return true; } if (x >= 480 && x < 495) { side = 1; return true; } return false;
    }
    if (pageId != "LoopSmooth" || overlay != Overlay::None || loopSample() < 0) return false;
    if (lsWide) { if (y < 119 || y >= 182) return false; if (x >= 32 && x < 46) { side = 0; return true; } if (x >= 590 && x < 606) { side = 1; return true; } return false; }
    const int z = qlZone (x, y); if (z == 6) { side = 0; return true; } if (z == 7) { side = 1; return true; } return false;
}

void Ui::scrollDown (int side, int dir)
{
    (void) side;
    const int q = loopSample(); if (q < 0) return;
    auto& sm = mem().samples[(size_t) q]; const long n = std::max (1L, sm.words);
    const int sgn = dir < 0 ? -1 : 1;                                                                // left button = left, right button = right
    if (tsLike())                                                                                    // like the Loop page (Point): a marked area moves by 1/8 of its length, otherwise the shown detail window moves by 1/8 (GUESS 10.12. step, taken over)
    {
        const long np = std::max (1L, (long) sm.pcm.size());
        long w0 = 0, wst = 1; if (! tsDetWin (w0, wst)) return;
        if (tsHas) { const long len = tsAb - tsAa, step = std::max (1L, len / 8); const long a = std::max (0L, std::min (np - 1 - len, tsAa + sgn * step)); tsAa = a; tsAb = a + len; return; }
        const long step = std::max (1L, (tsSearch ? 271L : 213L) * wst / 8); tsCur = std::max (0L, std::min (np - 1, tsCur + sgn * step)); return;
    }
    if (qlGraph != 0) { qlEdit (qlSel, sgn, 1); return; }                                          // Loop / R-Loop: moves the point
    const long win = qlWinOf (n), step = std::max (1L, win / 8);
    if (qlFit()) { const long len = qlAb - qlAa; const long a = std::max (0L, std::min (n - 1 - len, qlAa + sgn * step)); qlAa = a; qlAb = a + len; qlTime = qlTime; return; }
    qlWinStart = std::max (0L, std::min (n - 1, qlFrom (sm) + sgn * step)); qlZoomed = true;
}

void Ui::plSend (bool on)                                                                            // hands the listening command to the sound engine
{
    if (! onPreview) return;
    const int q = plZone == 15 && plSmp >= 0 ? plSmp : loopSample(); auto c = std::make_shared<PreviewCmd>();
    if (on && q >= 0)
    {
        const auto& sm = mem().samples[(size_t) q];
        c->id = plId; c->on = true; c->pcm = std::make_shared<const std::vector<int16_t>> (sm.pcm); c->fcode = sm.fcode;
        if (qlStereo)                                                                                  // Stereo: both samples of the pair are heard (-L left, -R right; user 11.12.)
        {
            const int pq = stereoPartner (q);
            if (pq >= 0) { const bool isL = sm.name.back() == 'L'; const auto& o = mem().samples[(size_t) pq]; c->pcm = std::make_shared<const std::vector<int16_t>> (isL ? sm.pcm : o.pcm); c->pcm2 = std::make_shared<const std::vector<int16_t>> (isL ? o.pcm : sm.pcm); }
        }
        c->a = plA; c->b = plB; c->dir = plDir; c->pct = plPct; c->wrap = plWrap;
    }
    else c->id = plId;
    onPreview (std::move (c));
}

void Ui::plStop() { const bool was = plZone >= 0; plMode = 0; plZone = -1; if (was) plSend (false); plSmp = -1; plGrp = -1; }

// speed / direction from the pointer (manual p.4-8: upper frame = left backward / right forward, the nearer to the edge the faster; left box = four stages 100/50/25/12 %).
// GUESS 10.12.: in the upper frame the percentage = distance from the centre / half width (capture: "<- 54%")
void Ui::plUpdate (int x, int y)
{
    if (plZone == 15 && plGrp < 0) { plPct = 100; plDir = 1; return; }                                   // wave box of Comp/Expand etc.: the whole sample at its speed
    if (plZone == 15)                                                                                   // Insert / Mixing / Combine: bar = speed + direction by x, left box = speed by y (as Time Stretch / Loop, Rule 5)
    {
        if (plInBar) { const double d = ((double) x - 262.0) / 232.0; plPct = std::max (1, std::min (100, (int) std::lround (std::fabs (d) * 100.0))); plDir = d < 0 ? -1 : 1; }
        else { static const int pc[4] = { 100, 50, 25, 12 }; plPct = pc[std::max (0, std::min (3, (y - (131 + 40 * std::max (0, plGrp))) * 4 / 21))]; plDir = 1; }
        return;
    }
    if (plZone == 14 && tsPlH)                                                                          // Time Stretch play bars: like the Loop page, speed and direction by the x position
    {
        const double d = ((double) x - (tsSearch ? 320.0 : 262.0)) / (tsSearch ? 290.0 : 232.0);       // enlarged view: like the Loop W.Graph
        plPct = std::max (1, std::min (100, (int) std::lround (std::fabs (d) * 100.0))); plDir = d < 0 ? -1 : 1; return;
    }
    if (plZone == 1 || plZone == 4 || plZone == 11)
    {
        const double cx = lsWide ? 320.0 : 262.0, hw = lsWide ? 290.0 : 232.0;
        const double d = ((double) x - cx) / hw;
        plPct = std::max (1, std::min (100, (int) std::lround (std::fabs (d) * 100.0)));
        plDir = d < 0 ? -1 : 1;
    }
    else
    {
        const bool tsLow = plZone == 14 && plB0y >= (tsSearch ? 110 : 158);                            // Time Stretch: left box beside the detail (y 158-190, enlarged 118-182) like the Loop page zone 8
        const int y0 = tsLow ? (tsSearch ? 118 : 158) : plZone == 14 ? (tsSearch ? wgw().lb0 : wg().lb0) : plZone == 3 ? 139 : plZone == 12 ? 78 : lsWide ? 119 : 158, h = tsLow ? (tsSearch ? 65 : 33) : plZone == 14 ? (tsSearch ? 40 : 28) : plZone == 3 ? 14 : plZone == 12 ? 24 : lsWide ? 63 : 33;
        const int stage = std::max (0, std::min (3, (y - y0) * 4 / std::max (1, h)));
        static const int pc[4] = { 100, 50, 25, 12 };
        plPct = pc[stage]; plDir = 1;
    }
    const int q = loopSample();
    if (plZone != 14 && q >= 0 && (mem().samples[(size_t) q].loopMode == 5 || mem().samples[(size_t) q].loopMode == 6)) plDir = -plDir;      // user 10.12.: mode RevOne and Rev -> the bars run backwards
}

void Ui::plStart (int zone, int x, int y)
{
    const int q = loopSample(); if (q < 0) return;
    const auto& sm = mem().samples[(size_t) q]; const long n = std::max (1L, sm.words);
    plZone = zone;
    if (zone == 14)                                                                                  // Time Stretch: left box of the strip plays From..To once, red bars (captures 15:35)
    {
        plWrap = false; plB0y = y;
        if (y >= (tsSearch ? 110 : 154))                                                             // bar above the detail / left box beside the detail = green: plays only the marked area, without area the shown detail window (user 12.12.: like the Loop page)
        {
            long w0 = 0, wst = 1;
            if (! tsHas && ! tsDetWin (w0, wst)) { plZone = -1; plMode = 0; return; }                 // GUESS 12.12.: no detail shown -> nothing to play
            plMode = 2;
            plA = tsHas ? tsAa : w0; plB = tsHas ? tsAb : w0 + (tsSearch ? 271 : 213) * wst - 1;
            if (! tsPlH && tsTime >= plA && tsTime <= plB) plA = tsTime;                              // left box beside the detail: from the Current Point, else from the beginning of the shown area (manual OP-760-1 p.4-8)
            plA = std::max (0L, std::min (n - 1, plA)); plB = std::max (plA, std::min (n - 1, plB));
        }
        else if (tsPlH)                                                                              // bar above the strip = red: plays the whole sample from the Start value (user 12.12.: like the Loop page)
        {
            plMode = 1; plA = std::max (0L, std::min (n - 1, sm.startW)); plB = n - 1;
        }
        else                                                                                         // left box of the strip: From..To (captures 15:35)
        {
            plMode = 1; plA = std::max (0L, wF()); plB = std::max (plA, std::min (n - 1, wT() >= 0 ? wT() : sm.susE));
            if (tsHas) { plA = std::max (0L, tsAa); plB = std::max (plA, std::min (n - 1, tsAb)); }                      // GUESS 11.12.: with a marked area the left box plays the area (open, user 12.12. only answered the bars)
        }
        plUpdate (x, y); plPos = plDir < 0 ? (double) plB : (double) plA; qlTime = -1; ++plId; plSend (true); return;
    }
    const bool red = zone == 1 || zone == 3 || zone == 12;                                           // red: play from the Start value; green: play of the marked area (user 10.12.)
    plMode = red ? 1 : 2;
    plA = red ? sm.startW : qlHas ? qlAa : qlFrom (sm);
    plB = red ? n - 1 : qlHas ? qlAb : std::min (n - 1, qlFrom (sm) + qlWinOf (n));
    if ((zone == 8 || zone == 13) && qlTime >= plA && qlTime <= plB) plA = qlTime;                 // left box beside graphic C: from the Current Point, else from the beginning of the shown area (manual OP-760-1 p.4-8)
    if (zone == 3 || zone == 12)                                                                     // left box beside the strip: Key On Mode (F2) decides where the sound starts (manual OP-760-1 p.4-9, Advanced p.3-49)
    {
        switch (qlKeyOn)
        {
            case 1: plA = sm.susS; plB = std::max (plA, sm.susE); break;                           // KeyLp: only the loop area
            case 2: plA = sm.susE; plB = n - 1; break;                                             // KeyEnd: from the loop end to the end of the data
            case 3: plA = sm.relS; plB = std::max (plA, sm.relE); break;                           // KeyR-L: only the release loop area
            case 4: plA = sm.relE; plB = n - 1; break;                                             // KeyR-E: from the release end to the end of the data
            default: break;                                                                        // KeyStr: from the Start value (loop mode as set)
        }
        plA = std::max (0L, std::min (n - 1, plA)); plB = std::max (plA, std::min (n - 1, plB));
    }
    plUpdate (x, y);
    plPos = plDir < 0 ? (double) plB : (double) plA;
    qlTime = (long) plPos;
    plWrap = (zone == 3 || zone == 12) && (qlKeyOn == 1 || qlKeyOn == 3);                              // KeyLp / KeyR-L: the area is played again and again while the button is held
    ++plId; plSend (true);
}

bool Ui::plBar (int& x0, int& x1, int& col) const
{
    if (plMode == 0) return false;
    x0 = 0; x1 = 0; col = plMode == 1 ? (int) Red : (int) Green; return true;
}

void Ui::qlSetPoint (int x)                                                   // click on the overview / wave strip: the edited point goes there
{
    const int q = loopSample();
    if (q < 0) return;
    const auto& sm = mem().samples[(size_t) q];
    qlMoveTo (std::max (0L, std::min (sm.words - 1, (long) std::lround ((double) (x - 32) * lsWpp (sm.words)))));
}

void Ui::qlMoveTo (long pos)                                                   // the edited point goes to pos (all limits apply)
{
    const int q = loopSample();
    if (q < 0) return;
    const auto& sm = mem().samples[(size_t) q];
    const long cur = qlVal (sm, qlSel);
    const long step = pos - cur;
    if (step == 0) return;
    // move step by step with qlEdit so that all limits apply; the engine is told once at the end
    qlQuiet = true;
    for (long k = 0, n = std::abs (step); k < n; ++k) if (! qlEdit (qlSel, step > 0 ? 1 : -1)) break;
    qlQuiet = false;
    if (onSound) onSound (std::make_shared<const DiskVolume> (mem()));
}

void Ui::qlTruncate()                                                          // F1 Trun: the data before Start and after the R-Loop End is deleted
{
    const int q = loopSample();
    if (q < 0) return;
    auto& sm = mem().samples[(size_t) q];
    const long a = sm.startW, b = qlVal (sm, 4), n = (long) sm.pcm.size();
    if (n == 0 || (a == 0 && b >= n - 1) || b < a || b >= n) return;
    sm.pcm = std::vector<int16_t> (sm.pcm.begin() + a, sm.pcm.begin() + b + 1);
    const double f = (double) sm.pcm.size() / (double) std::max (1L, sm.words);
    sm.sec *= f; sm.words = (long) sm.pcm.size(); sm.susS -= a; sm.susE -= a; sm.relS -= a; sm.startW = 0; sm.relE = sm.words - 1;
    sm.loopStartW = sm.susS; sm.loopEndW = sm.susE;
    if (onSound) onSound (std::make_shared<const DiskVolume> (mem()));
}

int Ui::qsSample() const
{
    int pi, pt, lo, hi;
    if (pageId == "PartialQS" || (qsLoop && qsFrom == "PartialQS"))                                  // Partial Quick Sampling: the first sample of the shown partial
    {
        if (! partOk() || curPartial < 0 || curPartial >= (int) mem().partials.size()) return -1;
        pt = curPartial;
    }
    else if (! qsData (pi, pt, lo, hi) || pt < 0) return -1;
    const auto& pa = mem().partials[(size_t) pt];
    int sl = 0; while (sl < 3 && pa.smp[sl] < 0) ++sl;
    return pa.smp[sl] >= 0 && pa.smp[sl] < (int) mem().samples.size() ? pa.smp[sl] : -1;
}

int Ui::loopSample() const
{
    if (tsSearch && (pageId == "Insert" || pageId == "Mixing" || pageId == "Combine")) return inTarget == 0 ? inSlot1() : inSlot2();      // W.Graph shows the target source
    return loopSampleBase();
}
int Ui::loopSampleBase() const
{
    if (qsLoop) return qsSample();
    const int slot = smpTarget >= 0 ? smpTarget : freeSlotIdx();
    return slotFilled (slot) ? slot : -1;
}

// F5 Exec: Smoothing = crossfade the end of the loop (and of the release loop) towards the data in front of its start, so that the jump back is continuous (manual Advanced Operation p.3-50; the exact algorithm is a guess)
void Ui::lsExec()
{
    const int q = loopSample(); if (q < 0) return;
    auto& sm = mem().samples[(size_t) q];
    if (sm.loopSm <= 1) { opCant ("   L-Length = 1"); return; }                    // capture of the user 11.12. 13:15: Confirmation "Can't Execute." / "L-Length = 1" / OK (the R-Loop counterpart is not seen)
    const long n = (long) sm.pcm.size(); if (n < 4) return;
    lsBak = sm.pcm; lsBakIdx = q; recSave (q);
    auto fade = [&] (long st, long en, int len)
    {
        const long L = std::min<long> (len, std::min (st, en - st));
        if (L < 1 || en >= n) return;
        for (long i = 0; i < L; ++i)
        {
            const double t = (double) (i + 1) / (double) L;
            const long d = en - L + 1 + i, sIdx = st - L + i;
            sm.pcm[(size_t) d] = (int16_t) std::lround ((1.0 - t) * sm.pcm[(size_t) d] + t * sm.pcm[(size_t) sIdx]);
        }
    };
    fade (sm.susS, sm.susE, sm.loopSm); fade (sm.relS, sm.relE < 0 ? n - 1 : sm.relE, sm.relSm);
    if (onSound) onSound (std::make_shared<const DiskVolume> (mem()));
}
void Ui::lsRecover()
{
    lsBak.clear(); lsBakIdx = -1;
    recRestore();
}

static void tsZoomIcons (Screen& s, int x, int y0, Col col = White);
// Loop & Smoothing, W.Graph: enlarged view (capture 09.12. 17:15; frames like the Search screen of the Sample pages, all numbers measured on the capture)
void Ui::drawLsWide (Screen& s, const DiskVolume::Smp& sm) const
{
    const int slot = loopSample(), n1 = slot + 1;
    const std::string num = std::to_string (n1);
    s.text (4, 0, "\004", Cyan);
    s.text (4, 1, "[" + std::string (3 - std::min<size_t> (3, num.size()), ' ') + num + "]", White);
    s.text (4, 6, sm.name.substr (0, 16), White);
    if (onSampSym (mx, my)) symbolHover (s, 32);                                                    // mouse over the symbol: framed (opens the sample list)
    if (overlay == Overlay::None && onSampName (mx, my))                                          // sample line lit as a bar like on the normal page (capture 09.12. 15.44)
    {
        s.cellFill (4, 1, 21, 1, White);
        s.text (4, 1, "[" + std::string (3 - std::min<size_t> (3, num.size()), ' ') + num + "]", Blue); s.text (4, 6, sm.name.substr (0, 16), Blue);
    }
    s.text (5, 1, "Mode:", Yellow);
    { const bool hm = my >= 40 && my < 48 && mx >= 6 * 16 && mx < 14 * 16;                           // GUESS 10.12.: mode value lit like the other fields (white bar, blue text)
      if (hm) s.cellFill (5, 6, 8, 1, White);
      s.text (5, 6, kLoopModes[std::max (0, std::min (6, sm.loopMode))], hm ? Blue : White); }
    if (plMode != 0) { s.text (5, 32, "[", Cyan); s.text (5, 33, plDir < 0 ? "\x91" : "\x93", Cyan); s.field (5, 34, 4, std::to_string (plPct) + "%", Cyan, -1, Align::Right); s.text (5, 38, "]", Cyan); }
    else { s.text (5, 32, "[", Cyan); s.text (5, 34, "---", Cyan); s.text (5, 38, "]", Cyan); }
    const long words = std::max (1L, sm.blocks * 4608L), n = (long) sm.pcm.size();
    const double spc = (double) words / 294.1;                                                  // words per column (2 logical px), same scale as the Search screen
    auto px = [&] (long pos) { return 32 + 2 * (int) ((double) pos / spc); };
    const int R = 582;                                                                          // frames run from x 30 to 611
    // ---- overview (rows 49-61), box under it (62-69)
    s.fill (30, 49, R, 21, Black);
    auto cf = [&] (int x, int y, int w, int h, Col c) { const int x0 = std::max (x, 32), x1 = std::min (x + w, 610); if (x1 > x0) s.fill (x0, y, x1 - x0, h, c); };       // user 11.12.: nothing may be drawn outside the box (cyan error right of the frame)
    {
        const int a0 = px (sm.startW), a1 = px (sm.relS), e = px (std::max (sm.relS, sm.relE)), a = px (sm.susS), b = std::max (a + 1, px (sm.susE));
        cf (a0, 53, a1 - a0 + 2, 8, Blue);                                                // blue from Start to the R-Loop start (capture), black before and after
        cf (a0, 50, a1 - a0 + 2, 3, Cyan);                                                  // bar Start .. R-Loop start
        cf (a, 54, b - a + 2, 1, Cyan); cf (a, 56, b - a + 2, 1, Cyan); cf (a, 55, 2, 1, Cyan); cf (b, 55, 2, 1, Cyan);          // loop outline
        cf (a1, 59, e - a1 + 2, 1, Cyan); cf (a1, 58, 2, 3, Cyan); cf (e, 58, 2, 3, Cyan);                                          // release part
        cf (a, 63, 2, 3, Cyan); cf (b, 63, 2, 6, Cyan); cf (e, 66, 2, 3, Cyan);                                                      // marker ticks in the box under the overview
    }
    for (int y : { 49, 69, 72, 102 }) s.fill (30, y, R, 1, Yellow);
    s.fill (30, 61, R, 2, Yellow);
    s.fill (30, 76, R, 2, Yellow);
    s.fill (32, 73, R - 4, 3, Black); s.fill (32, 78, R - 4, 24, Black);
    s.fill (30, 49, 2, 21, Yellow); s.fill (610, 49, 2, 21, Yellow); s.fill (30, 72, 2, 31, Yellow); s.fill (610, 72, 2, 31, Yellow);
    s.fill (11, 77, 14, 1, Yellow); s.fill (10, 77, 2, 26, Yellow); s.fill (24, 77, 2, 26, Yellow); s.fill (10, 102, 16, 1, Yellow); s.fill (12, 78, 12, 24, Black);       // box on the left of the strip
    // ---- strip with the whole wave (rows 78-101), centre line 89
    const long selPos = qlVal (sm, qlSel);
    const long win = qlDrag ? std::max (1L, qlDb - qlDa) : qlFit() ? std::max (1L, qlAb - qlAa) : std::min (words, 271 * lsStride (words, qlZx, 271));      // same window as the detail curve (manual Advanced p.3-67: the black box shows which part of the wave the display covers)
    {
        const int cols = std::max (1, (int) std::lround ((double) win / spc));
        const int xs = px (selPos), hx0 = qlDrag ? px (qlDa) : qlFit() ? px (qlAa) : qlHas ? px (qlAa) : xs - cols - 1, hx1 = qlDrag ? std::max (hx0 + 1, px (qlDb) + 1) : qlFit() ? std::max (hx0 + 1, px (qlAb) + 1) : hx0 + 2 * cols - 1;            // GUESS 09.12.: block position without a marked area (capture: centred on the point, 58 px)
        const int x0 = std::max (32, hx0), x1 = std::min (609, hx1);
        if (n > 0 && x1 >= x0) s.fill (x0, 78, x1 - x0 + 1, 24, Cyan);
        s.fill (32, 89, 578, 1, White);
        if (n > 0)
            for (int c = 0; c < 288; ++c)
            {
                const long a0 = (long) ((double) c * spc); if (a0 >= n) break;
                const long b0 = std::min (n, std::max (a0 + 1, (long) ((double) (c + 1) * spc)));
                int lo = 0, hi = 0; for (long i = a0; i < b0; ++i) { lo = std::min<int> (lo, sm.pcm[(size_t) i]); hi = std::max<int> (hi, sm.pcm[(size_t) i]); }
                const int up = std::min (11, (int) std::floor (hi * 12.0 / 32768.0)), dn = std::min (12, (int) std::floor (-lo * 12.0 / 32768.0));      // 12 rows for full scale: least-squares fit to the capture 09.12. 17:15 (mean error 0.08 rows)
                s.fill (32 + 2 * c, 89 - up, 2, up + dn + 1, 32 + 2 * c + 1 >= x0 && 32 + 2 * c <= x1 ? (qlDrag ? Red : Blue) : White);
            }
        if (qlTime >= 0) { const int xr = px (qlTime); if (xr >= 33 && xr <= 608) s.fill (xr, 78, 2, 24, Red); }
    }
    // ---- [St SL Ls Ed Rs Re]: value and data (row 13)
    {
        static const char* pl[6] = { "St", "SL", "Ls", "Ed", "Rs", "Re" }; static const int pc[6] = { 2, 5, 8, 11, 14, 17 };
        const int sel = qlSel == 0 ? (qlStLp ? 1 : 0) : qlSel + 1;                              // St / SL (ST&LP), Loop, End, R-Loop, R-End
        s.text (13, 1, "[", Yellow);
        for (int i = 0; i < 6; ++i) s.text (13, pc[i], pl[i], i == sel ? Red : Cyan);
        s.text (13, 19, "]:", Yellow); s.text (13, 30, "D:", Yellow);
        s.field (13, 22, 7, std::to_string (selPos), White, -1, Align::Right);
        s.field (13, 32, 6, std::to_string (selPos >= 0 && selPos < n ? (int) sm.pcm[(size_t) selPos] : 0), White, -1, Align::Right);
    }
    // ---- detail (rows 118-182): frame as on the Search screen
    s.fill (11, 118, 14, 1, Yellow); s.fill (10, 118, 2, 65, Yellow); s.fill (24, 118, 2, 65, Yellow); s.fill (10, 182, 16, 1, Yellow); s.fill (12, 119, 12, 63, Black);
    s.fill (30, 118, R, 1, Yellow); s.fill (30, 182, R, 1, Yellow); s.fill (30, 119, 2, 64, Yellow); s.fill (610, 119, 2, 64, Yellow); s.fill (32, 119, R - 4, 63, Black);
    s.fill (46, 113, 546, 5, Black); s.fill (46, 113, 546, 1, Yellow); s.fill (46, 117, 546, 1, Yellow); s.fill (46, 113, 2, 5, Yellow); s.fill (590, 113, 2, 5, Yellow);
    s.fill (44, 119, 4, 63, Yellow); s.fill (594, 119, 4, 63, Yellow); s.fill (590, 119, 2, 63, Yellow);                                  // bars 4 px (2 screen px) at 44 / 594, thin line 590 (capture 17:15)
    if (n > 0)
    {
        // detail curve: one point per column (2 px), 4 words per column, joined vertically; fit to the capture 09.12. 17:15 (window start 7729 = start of the marked area, correlation 0.95; green line at 8437 = Start fits to 1 column)
        static const double gain[6] = { 32, 16, 8, 4, 2, 1 };
        const double g = gain[std::max (0, std::min (5, qlZy))];
        const long stride = qlFit() ? std::max (1L, (qlAb - qlAa + 270) / 271) : lsStride (n, qlZx, 271), from = qlFrom (sm);      // GUESS 09.12.: without a marked area the point lies at column 177 (as in the capture)
        const long lvP = qlMoveL && ! qlNorm && qlZy != 5 ? (qlTime >= 0 ? qlTime : selPos) : -1;                      // Move.L On: level of the current point (red line, else the selected point: GUESS 12.12.) on the centre line, as far as possible (manual Adv. p.3-67)
        const double lvOff = lvP >= 0 && lvP < n ? std::max (-(32768.0 - 32768.0 / g), std::min (32768.0 - 32768.0 / g, (double) sm.pcm[(size_t) lvP])) : 0.0;
        auto yOf = [&] (long i) { const double v = ((i >= 0 && i < n ? sm.pcm[(size_t) i] : 0) - lvOff) / 32768.0 * g; return 150 + (int) std::lround (std::max (-1.0, std::min (1.0, v)) * -31.0); };       // 31 rows each way = full detail height (more resolution; the 25 rows of 09.12. were only a fit estimate)
        // fine line: per column the envelope of its words; to the neighbour the line is split at the middle (each column takes half of the jump) -> thin, no vertical smear
        int lo[271], hi[271], fi[271], la[271], cols = 0;
        for (int c = 0; c < 271; ++c)
        {
            const long lpE = qlGraph == 1 ? sm.susE : qlVal (sm, 4), lpB = qlGraph == 1 ? sm.susS : sm.relS;       // Loop / R-Loop graph: left half ends at the loop end, right half starts at the loop start (like the normal view)
            const long a = qlGraph == 0 ? from + (long) c * stride : c < 135 ? lpE - (long) (135 - c) * stride : lpB + (long) (c - 136) * stride;
            if (qlGraph != 0 && c == 135) { lo[c] = 999; hi[c] = -999; fi[c] = la[c] = 150; cols = c + 1; continue; }        // yellow divider column
            if (a >= n && qlGraph == 0) break;
            if (a >= n || a < 0) { lo[c] = 999; hi[c] = -999; fi[c] = la[c] = 150; cols = c + 1; continue; }
            int l = 999, h = -999, f0 = 0, l0 = 0;
            for (long k = 0; k < 1; ++k) {       // one point per column (first word) at every zoom level, like the device (zoom captures 10.12.)
                const long i2 = a + k; if (i2 < 0 || i2 >= n) continue; const int y = std::max (119, std::min (181, yOf (i2))); if (h < l) { f0 = y; } l = std::min (l, y); h = std::max (h, y); l0 = y; if (k == 0) f0 = y; }
            if (h < l) { lo[c] = 999; hi[c] = -999; fi[c] = la[c] = 150; cols = c + 1; continue; }
            lo[c] = l; hi[c] = h; fi[c] = f0; la[c] = l0; cols = c + 1;
        }
        if (qlNorm) { for (int c = 0; c < cols; ++c) if (lo[c] != 999) { lo[c] = std::min (lo[c], 150); hi[c] = std::max (hi[c], 150); } }      // [Norm]: filled from the centre line (GUESS for the large view: same as the normal view)
        else { bool vd[271]; for (int c = 0; c < cols; ++c) vd[c] = lo[c] != 999; waveLineCols (fi, vd, cols, lo, hi); }       // [Fast]: one line, drawn like the device firmware (see waveLineCols; was: 'join' fitted to captures)
        for (int c = 0; c < cols; ++c) if (lo[c] != 999) s.fill (48 + 2 * c, lo[c], 2, hi[c] - lo[c] + 1, White);
        if (qlGraph != 0) s.fill (48 + 2 * 135, 119, 2, 63, Yellow);
        if (qlGraph == 0 && selPos >= from && selPos < from + 271 * stride) s.fill (48 + 2 * (int) ((selPos - from) / stride), 119, 2, 63, Green);          // green line = the point selected for editing (manual OP-760-1: "The point selected for edited is indicated by a green line")
        if (qlGraph == 0 && qlTime >= from && qlTime < from + 271 * stride) s.fill (48 + 2 * (int) ((qlTime - from) / stride), 119, 2, 63, Red);
    }
    // ---- bottom row 23
    static const char* gm[3] = { "Point", "Loop", "R-Loop" };
    s.text (23, 1, "[", Cyan); s.field (23, 2, 5, gm[qlGraph], White, -1, Align::Center); s.text (23, 7, "]", Cyan);
    s.text (23, 9, "Zoom", Yellow); s.text (23, 14, "X:", Yellow); s.text (23, 20, "Y:", Yellow); s.text (23, 26, "L:", Yellow);
    tsZoomIcons (s, 258, 185);                                                                           // same symbol at every zoom level (captures 10.12.)
    s.field (23, 22, 3, qlZy == 5 ? "Max" : std::to_string (qlZy + 1), White, -1, Align::Left);
    s.text (23, 28, qlNorm ? "---" : qlMoveL ? "On" : "Off", White);
    s.text (23, 32, "[", Cyan); s.text (23, qlNorm ? 33 : 34, qlNorm ? "Norml" : "Fast", White); s.text (23, 38, "]", Cyan);
    if (plMode != 0)                                                                                     // play display (film 10.12., 80-89 s): green bar over the strip, red bar in the bar above the detail
    {
        const int xa = px (plA), xb = px ((long) plPos);
        s.fill (std::min (xa, xb), 78, std::max (2, std::abs (xb - xa) + 2), 2, plMode == 1 ? Red : Green);
        const long from = qlFrom (sm), stg = qlFit() ? std::max (1L, (qlAb - qlAa + 270) / 271) : lsStride (n, qlZx, 271);
        const long dc = std::max (0L, std::min (270L, (long) (plPos - (double) from) / stg));
        if (plPos >= (double) from) s.fill (48, 114, 2 * (int) dc + 2, 3, Red);
    }
    if (overlay == Overlay::None)                                                                        // mouse over a box: its frame turns Magenta, boxes split like the normal view (user 11.12.)
    {
        const int z = qlZoneW (mx, my);
        if (z >= 0) { const auto& q = kQlZw[z]; s.fill (q.fx, q.fy, q.fw, 1, Magenta); s.fill (q.fx, q.fy + q.fh - 1, q.fw, 1, Magenta); s.fill (q.fx, q.fy, 2, q.fh, Magenta); s.fill (q.fx + q.fw - 2, q.fy, 2, q.fh, Magenta); }
        const int fw = lsWField (mx, my);                                                                // fields: white bar, blue text (like the normal page)
        if (fw == 20) s.field (23, 2, 5, gm[qlGraph], Blue, White, Align::Center);
        else if (fw == 21) { s.cellFill (23, 16, 3, 1, White); tsZoomIcons (s, 258, 185, Blue); }
        else if (fw == 22) s.field (23, 22, 3, qlZy == 5 ? "Max" : std::to_string (qlZy + 1), Blue, White, Align::Left);
        else if (fw == 23) s.field (23, 28, 3, qlNorm ? "---" : qlMoveL ? "On" : "Off", Blue, White, Align::Left);
        else if (fw == 25) s.field (23, 33, 5, qlNorm ? "Norml" : "Fast", Blue, White, Align::Right);
        else if (fw == 100) s.field (13, 22, 7, std::to_string (selPos), Blue, White, Align::Right);
        else if (fw >= 101) { static const char* pl[6] = { "St", "SL", "Ls", "Ed", "Rs", "Re" }; static const int pc[6] = { 2, 5, 8, 11, 14, 17 }; s.cellFill (13, pc[fw - 101], 2, 1, White); s.text (13, pc[fw - 101], pl[fw - 101], Blue); }       // GUESS 11.12.: label lit like the other fields (white bar, blue text)
    }
}

// Sampling Loop (F4 Loop of Performance Q-Sampling): layout measured on photos of the real unit, behaviour from the manual (Advanced Operation p.3-48, 3-66)
void Ui::drawQsLoop (Screen& s) const
{
    const int slot = smpTarget >= 0 ? smpTarget : freeSlotIdx();
    const int q = loopSample();                                                                  // Sample menu page: the chosen slot (empty slot: empty page, photo)
    const DiskVolume::Smp* sm = q >= 0 ? &mem().samples[(size_t) q] : nullptr;
    static const char* kRate[8] = { "48", "44.1", "24", "22.05", "30", "15", "32", "16" };
    const int n1 = (qsLoop ? q : slot) + 1; const std::string num = std::to_string (n1);
    if (! qsLoop && lsWide && sm) { drawLsWide (s, *sm); return; }
    s.text (4, 0, "\004", Cyan);
    if (! qsLoop && onSampSym (mx, my)) symbolHover (s, 32);                                       // mouse over the symbol: framed (opens the sample list)
    if (! qsLoop && ! sm) { s.text (4, 1, "[" + std::string (3 - std::min<size_t> (3, num.size()), ' ') + num + "]", White); smpNumHover (s, num); s.text (4, 6, "-", White); s.text (4, 9, ":", White); s.field (4, 19, 3, num, White, -1, Align::Right); }
    else { s.text (4, 1, "[" + std::string (3 - std::min<size_t> (3, num.size()), ' ') + num + "]", qsLoop ? Cyan : White); smpNumHover (s, num); if (sm) s.text (4, 6, sm->name.substr (0, 16), qsLoop ? Cyan : White); }
    if (! qsLoop && sm && overlay == Overlay::None && onSampName (mx, my))        // capture 09.12. 15.44: the sample line is lit as a bar (cells 1-21 like on the Patch / Sampling pages), text blue
    {
        s.cellFill (4, 1, 21, 1, White);
        s.text (4, 1, "[" + std::string (3 - std::min<size_t> (3, num.size()), ' ') + num + "]", Blue); s.text (4, 6, sm->name.substr (0, 16), Blue);
    }
    if (! qsLoop && ! sm && overlay == Overlay::None && onSampName (mx, my))         // empty sample position: the same bar as a named sample (user 11.12.)
    {
        s.cellFill (4, 1, 21, 1, White);
        s.text (4, 1, "[" + std::string (3 - std::min<size_t> (3, num.size()), ' ') + num + "]", Blue); s.text (4, 6, "-", Blue); s.text (4, 9, ":", Blue); s.field (4, 19, 3, num, Blue, (int) White, Align::Right);
    }
    { const bool hk = ! qsLoop && onOrigKey (mx, my);                                                     // capture 09.12. 15.51: bar over columns 26-38, text blue
      if (hk) s.cellFill (4, 26, 13, 1, White);
      s.text (4, 26, "Orig Key:", hk ? Blue : Yellow);
      if (! qsLoop && ! sm) s.text (4, 36, "---", Cyan); else s.field (4, 35, 4, sm ? noteName (sm->key) : "", hk ? Blue : White, -1, Align::Right); }
    s.text (5, 1, "Length:", Cyan);
    if (! qsLoop && ! sm) { s.text (5, 9, "--", Cyan); s.text (5, 12, "sec/" + timeStr (std::floor (freeSec() * 10.0 + 1e-6) / 10.0) + "sec", Cyan); }
    else s.text (5, 10, (sm ? timeStr (sm->sec) : std::string ("0,0")) + "sec/" + timeStr (std::floor (freeSec() * 10.0 + 1e-6) / 10.0) + "sec", Cyan);       // photo: 341,9sec (free time rounded down)
    s.text (5, 26, "Rate:", Cyan);
    if (! qsLoop && ! sm) { s.text (5, 32, "---", Cyan); s.text (5, 36, "KHz", Cyan); } else s.field (5, 31, 8, sm ? std::string (kRate[sm->fcode & 7]) + "KHz" : "", Cyan, -1, Align::Right);      // photo 15.12. 14:03: "Rate: 44.1KHz", right edge as Orig Key (8 cells: 22.05KHz fits)       // colour check 09.12.: the rate is cyan on the unit (like Length)
    static const char* lab[5] = { "Start", "Loop", "   End", "R-Loop", "   End" };
    static const char* rl[5] = { "Mode", "Fine", "Tune", "Fine", "Tune" };
    const int fh = qlField (mx, my);
    for (int r = 0; r < 5; ++r)
    {
        const int row = 7 + r;
        s.text (row, 1, "\x93", (qsLoop || sm) && r == qlSel ? Red : Cyan);                                      // arrow of the ROM font; red = the point that is edited
        if (r > 0) s.text (row, 0, "*", Cyan);
        if (overlay == Overlay::None && (qsLoop || sm))                                                       // photos 09.12.: frame around the arrow / the "*" under the pointer
        {
            if (fh == 70 + r) { s.cellFill (row, 1, 1, 1, r == qlSel ? Red : Cyan); s.text (row, 1, "\x93", Blue); }          // photos 09.12.: inverted (cell in the glyph colour, glyph blue)
            if (r > 0 && fh == 40 + r) { s.cellFill (row, 0, 1, 1, Cyan); s.text (row, 0, "*", Blue); }       // GUESS 09.12.: colour of the inverted "*" cell (cyan) - the capture shows it but the exact colour was not measured
        }
        s.text (row, 2, r == 0 && qlStLp ? "ST&LP" : lab[r], r == qlSel || (! qsLoop && r == 0) ? Cyan : Yellow);
        if (overlay == Overlay::None && fh == 30 && r == 0 && (qsLoop || sm)) { s.cellFill (row, 2, 5, 1, Cyan); s.text (row, 2, qlStLp ? "ST&LP" : "Start", Blue); }          // photo 09.12.: Start label lit in cyan (text width)       // Start label cyan, text width, Select/-: seen on the capture; for the other rows (Loop..End) NOT seen
        if (overlay == Overlay::None && fh == 50 + r && (qsLoop || sm) && mx >= 2 * kCellW) { s.cellFill (row, 2, 11, 1, White); s.text (row, 2, r == 0 && qlStLp ? "ST&LP" : lab[r], Blue); }          // photo 09.12.: the label bar (columns 2-12) turns grey       // GUESS 09.12.: grey bar over the label (columns 2-12, Dec/Inc) for Loop..End - the pointer position of the capture was not visible
        const bool h = overlay == Overlay::None && fh == r;
        int g0 = 0, gn = 0; long gs = 1; const bool grp = h && qlGroup (r, mx, g0, gn, gs);
        const std::string vs = sm ? std::to_string (qlVal (*sm, r)) : "-";
        s.field (row, 12, 7, vs, h && ! grp ? Blue : White, h && ! grp ? White : -1, Align::Right);
        if (grp) s.field (row, g0, gn, po (vs).substr (po (vs).size() - (size_t) (19 - g0), (size_t) gn), Blue, White, Align::Right);        // the digit pair under the pointer
        s.text (row, 22, rl[r], Yellow);
        std::string v = qsLoop ? "0" : r == 0 ? "-------" : "-";
        if (sm) v = r == 0 ? kLoopModes[std::max (0, std::min (6, sm->loopMode))] : std::to_string (r == 1 ? sm->lpFine : r == 2 ? sm->lpTune : r == 3 ? sm->rlFine : sm->rlTune);
        const bool h2 = overlay == Overlay::None && fh == 10 + r;
        int h0 = 0, hn = 0; long hs = 1; const bool grp2 = h2 && qlGroup (10 + r, mx, h0, hn, hs);
        if (h2 && ! qsLoop) { s.cellFill (row, 22, 17, 1, White); s.text (row, 22, rl[r], Blue); }          // photo 08.12.: grey bar label + value in blue; user 11.12.: only up to the end of the number entry (col 38), not to the edge
        s.field (row, 32, 7, v, h2 && ! grp2 ? Blue : White, h2 && ! grp2 ? White : -1, Align::Right);
        if (grp2) s.field (row, h0, hn, po (v).substr (po (v).size() - (size_t) (39 - h0), (size_t) hn), Blue, White, Align::Right);
    }
    // ---- graphs: every frame is a 1 px line measured on the photos (grey = White, olive = Yellow), coordinates in logical pixels
    const long words = sm ? std::max (1L, sm->words) : 1;
    auto px = [&] (long pos) { return 32 + 2 * (int) ((double) pos / lsWpp (words) / 2.0); };       // overview / strip: 208 screen pixels (x 32..448), positions floor-quantised to a screen pixel (photo bd493bcc 08.12.: loop marks x 440 / 446, black from 448) for the whole sample
    const long selPos = sm ? qlVal (*sm, qlSel) : 0;
    const long win = qlWinOf (words);
    const bool hovOv = overlay == Overlay::None && qlZone (mx, my) == 0;
    const Col fOv = hovOv ? Magenta : Yellow;                                                           // hover: the outer frame of the overview turns violet
    // overview: bar 3 rows, loop outline (3 rows), release marker, black beyond the end of the sample
    // photo: upper bar = Start .. R-Loop start, lower bar = R-Loop start .. R-Loop end, black beyond the R-Loop end (same scale as the strip)
    {
        // capture 10.12. (sample 7, 13821 words): upper bar = Start .. Loop END (black after it), the release loop only as a short bar at its position (far right); with Loop End = R-Loop start this equals the older photo
        const int e = sm ? px (sm->susE) : 448, a0 = sm ? std::max (32, px (sm->startW)) : 33, a1 = e;
        if (! qsLoop && ! sm) s.fill (32, 114, 461, 11, Black);
        else if (! qsLoop) { if (e < 492) s.fill (e + 1, 114, 492 - e, 11, Black); }
        else if (e < 492) s.fill (e + 1, 114, 492 - e, 10, Black);
        if (sm || qsLoop) s.fill (a0, 114, std::max (1, std::min (493, a1) - a0 + 1), 3, Cyan);
        if (sm) { const int r0 = px (sm->relS), r1 = std::max (r0 + 1, px (sm->relE)); if (r0 > a1 + 1) s.fill (std::max (33, r0), 121, std::max (2, std::min (493, r1) - r0 + 1), 3, Cyan); else if (qsLoop || r1 - a1 >= 2) s.fill (std::max (33, a1), 121, std::max (2, std::min (493, r1) - a1 + 1), 3, Cyan); }
    }
    s.fill (30, 113, 465, 1, hovOv ? Magenta : Yellow);                                                // top
    if (qsLoop) s.fill (30, 124, 465, 1, fOv);                                                         // bottom
    if (qsLoop) { s.fill (30, 113, 2, 12, fOv); s.fill (493, 113, 2, 12, fOv); }                                        // verticals 2 px = as thick (on the screen) as the 1 row horizontals                                       // left / right
    if (sm)
    {
        const int a = px (sm->susS), b = std::max (a + 1, px (sm->susE));
        s.fill (a, 118, b - a + 1, 1, Cyan); s.fill (a, 120, b - a + 1, 1, Cyan); s.fill (a, 119, 1, 1, Cyan); s.fill (b, 119, 1, 1, Cyan);
    }
    // wave strip: grey outer line, olive double line, black field; zoom box on the left
    if (qsLoop)
    {
        s.fill (30, 126, 465, 1, Yellow); s.fill (30, 153, 465, 1, Yellow);
        s.fill (30, 126, 2, 28, Yellow); s.fill (493, 126, 2, 28, Yellow);
        s.fill (32, 127, 461, 3, Black); s.fill (30, 130, 465, 2, Yellow); s.fill (32, 132, 461, 21, Black);
        s.fill (11, 131, 14, 1, Yellow); s.fill (10, 131, 2, 23, Yellow); s.fill (23, 132, 2, 22, Yellow); s.fill (10, 153, 15, 1, Yellow); s.fill (12, 132, 11, 21, Black);
    }
    else        // Sample menu page (photo 03.12.), rows exactly as on the photo (square pixel grid, no edge-row shifts): overview 113-124, thick line 125-126, box 127-132 (line 133), strip line 135 .. 152 with thick line 138-139, zoom box 139-152
    {
        s.fill (30, 125, 465, 1, fOv); s.fill (30, 126, 465, 1, Yellow); s.fill (30, 113, 2, 13, fOv); s.fill (493, 113, 2, 13, fOv);       // overview bottom = row 125 (row 126 = top of the box below; user 11.12.: the violet frame must not get 2 rows thick)
        s.fill (30, 126, 2, 8, Yellow); s.fill (493, 126, 2, 8, Yellow); s.fill (32, 127, 461, 6, Black); s.fill (30, 133, 465, 1, Yellow);                       // user 11.12.: no black line (row 134) between the 2nd and 3rd box - blue                  // box under the overview
        s.fill (30, 135, 465, 1, Yellow); s.fill (30, 152, 465, 1, Yellow); s.fill (30, 135, 2, 18, Yellow); s.fill (493, 135, 2, 18, Yellow);               // wave strip
        s.fill (32, 136, 461, 2, Black); s.fill (30, 138, 465, 2, Yellow); s.fill (32, 140, 461, 12, Black);
        s.fill (11, 139, 14, 1, Yellow); s.fill (10, 139, 2, 14, Yellow); s.fill (23, 139, 2, 14, Yellow); s.fill (10, 152, 15, 1, Yellow); s.fill (12, 140, 11, 12, Black);   // zoom box
    }
    // photo 08.12.: marker ticks of the loop start (3 rows) and loop end (rows 122-132) in the box under the overview
    if (sm && ! qsLoop) { const int a = px (sm->susS), b = std::max (a + 1, px (sm->susE)); s.fill (a, 127, 2, 3, Cyan); s.fill (b, 122, 2, 3, Cyan); s.fill (b, 127, 2, 6, Cyan); }
    if (sm && ! qsLoop) { s.fill (30, 125, 465, 1, fOv); s.fill (30, 126, 465, 1, Yellow); }                                                  // the thick line stays on top of the tick
    const int sy0 = qsLoop ? 132 : 140, sh = qsLoop ? 21 : 12, sc = qsLoop ? 141 : 145, sa = qsLoop ? 9 : 5;          // wave field of the strip: first row, rows, centre line, amplitude
    bool hl = false; int hx1 = 0, hx2 = -1;
    if (sm && ! sm->pcm.empty() && qlGraph == 0 && (qsLoop || lsGraph))                                   // part that the graph below shows: inverted (cyan field, blue wave)
    {
        const int hw = std::max (1, (int) std::lround ((double) win / lsWpp (words) / 2.0)), xs = px (selPos) + 1;
        (void) xs; const int xf = px (qlHas ? qlAa : qlFrom (*sm));                                                    // window starts at the selected point / the marked area (captures 10.12.)
        hx1 = std::max (33, xf); hx2 = std::min (448, xf + 2 * hw - 1);
        if (qlDrag) { hx1 = std::max (33, px (qlDa)); hx2 = std::min (448, std::max (hx1, px (qlDb))); }
        else if (qlFit()) { hx1 = std::max (33, px (qlAa)); hx2 = std::min (448, std::max (hx1, px (qlAb))); }
        hl = hx2 >= hx1;
        if (hl) s.fill (hx1, sy0, hx2 - hx1 + 1, sh, Cyan);
    }
    if (sm || qsLoop) s.fill (32, sc, 461, 1, White);                                                                   // centre line, also beyond the end of the sample
    if (sm && ! sm->pcm.empty())
    {
        const long n = (long) sm->pcm.size(); const int W = std::min (460, 2 * (int) ((double) n / lsWpp (n) / 2.0));
        for (int x = 0; x < W; x += 2)                                                                       // one screen pixel = 2 logical columns
        {
            const long o4 = qsLoop ? 0 : 4;                                                                 // Sample menu page: bins start 4 words late (fitted to photo bd493bcc: 185 of 205 columns identical vs 166)
            const long a = std::min (n - 1, (long) ((long long) x * n / W) + o4), b = std::min (n, std::max (a + 1, (long) ((long long) (x + 2) * n / W) + o4));
            int lo = 0, hi = 0; for (long i = a; i < b && i < n; ++i) { lo = std::min<int> (lo, sm->pcm[(size_t) i]); hi = std::max<int> (hi, sm->pcm[(size_t) i]); }
            const int y0 = sc - (qsLoop ? (int) std::lround (hi * (double) sa / 32768.0) : (int) std::floor (hi * 6.0 / 32768.0)), y1 = sc + (qsLoop ? (int) std::lround (-lo * (double) sa / 32768.0) : (int) std::floor (-lo * 6.0 / 32768.0));       // Sample menu page: 6 rows per full scale, rounded down (fitted to photo bd493bcc: 185 of 205 columns identical)
            s.fill (32 + x, std::min (y0, sc), 2, std::max (1, y1 - std::min (y0, sc) + 1), hl && 32 + x + 1 >= hx1 && 32 + x <= hx2 ? (qlDrag ? Red : Blue) : White);
        }
    }
    // detail graph: boxes on the left, frame, start / end bars, bracket over the shown part
    s.fill (11, 158, 14, 1, Yellow); s.fill (10, 158, 2, 33, Yellow); s.fill (23, 159, 2, 32, Yellow); s.fill (10, 190, 15, 1, Yellow); s.fill (12, 159, 11, 31, Black);
    s.fill (30, 158, 465, 1, Yellow); s.fill (30, 190, 465, 1, Yellow); s.fill (30, 159, 2, 31, Yellow); s.fill (493, 159, 2, 31, Yellow); s.fill (32, 159, 461, 31, Black);
    if (qsLoop) { s.fill (46, 155, 429, 1, Yellow); s.fill (46, 157, 429, 1, Yellow); s.fill (46, 155, 2, 3, Yellow); s.fill (473, 155, 2, 3, Yellow); }
    else { s.fill (46, 155, 429, 2, Black); s.fill (46, 154, 429, 1, Yellow); s.fill (46, 157, 429, 1, Yellow); s.fill (46, 154, 2, 4, Yellow); s.fill (473, 154, 2, 4, Yellow); }       // photo 08.12.: rows 153, 155, 156 inside the bracket are black       // Sample menu page: top line 154 (photo)
    s.fill (44, 159, 3, 31, Yellow); s.fill (478, 159, 3, 31, Yellow); s.fill (474, 159, 1, 31, Yellow);
    { static const double gz[6] = { 32, 16, 8, 4, 2, 1 }; const int hh = std::max (1, (int) std::lround (31.0 / gz[std::max (0, std::min (5, qlZy))])); if (qsLoop || (sm && lsGraph)) s.fill (474, 159 + (31 - hh) / 2, 4, hh, Green); }      // manual: the box at the right edge shows which part of the level range the graph displays (Max = all); green is from the photos
    if (sm && ! sm->pcm.empty() && (qsLoop || lsGraph))
    {
        static const double gain[6] = { 32, 16, 8, 4, 2, 1 };
        const double g = gain[std::max (0, std::min (5, qlZy))];
        const long n = (long) sm->pcm.size();
        const long lvP = qlMoveL && ! qlNorm && qlZy != 5 ? (qlTime >= 0 ? qlTime : selPos) : -1;                      // Move.L On (as in the enlarged view)
        const double lvOff = lvP >= 0 && lvP < n ? std::max (-(32768.0 - 32768.0 / g), std::min (32768.0 - 32768.0 / g, (double) sm->pcm[(size_t) lvP])) : 0.0;
        auto yOf = [&] (long i) { const double v = ((i >= 0 && i < n ? sm->pcm[(size_t) i] : 0) - lvOff) / 32768.0 * g; return (int) std::floor (173.25 + std::max (-1.0, std::min (1.0, v)) * -14.0 + 0.5); };       // fitted to the zoom captures 10.12. (sample 7, 200 columns: mean error 0.24 rows): centre 173.25, 14 rows for full scale
        auto half = [&] (int x0, int w, long from, long cnt)       // draws cnt samples starting at from into w px: thin line (envelope per column, jumps split in the middle between two columns)
        {
            const int nc = w / 2; int lo[256], hi[256], fi[256], la[256]; bool ok[256];
            for (int c = 0; c < nc && c < 256; ++c)
            {
                const long a = from + (long) ((long long) (2 * c) * cnt / w), b = std::max (a + 1, from + (long) ((long long) (2 * c + 2) * cnt / w));
                ok[c] = a >= 0 && a < n; if (! ok[c]) continue;
                lo[c] = 999; hi[c] = -999;
                (void) b; { const int y = yOf (a); fi[c] = la[c] = y; lo[c] = hi[c] = y; }                    // one point per column (zoom captures 10.12.: the first word of the column fits best, mean/envelope are worse)
            }
            if (qlNorm) { for (int c = 0; c < nc && c < 256; ++c) if (ok[c]) { lo[c] = std::min (lo[c], 173); hi[c] = std::max (hi[c], 173); } }      // [Norm] (capture 10.12.): filled from the centre line to the value
            else waveLineCols (fi, ok, std::min (nc, 256), lo, hi);                                          // [Fast]: one line, drawn like the device firmware (see waveLineCols)
            for (int c = 0; c < nc && c < 256; ++c) if (ok[c]) s.fill (x0 + 2 * c, lo[c], 2, hi[c] - lo[c] + 1, White);
        };
        if (qlGraph == 0) half (48, 426, qlFrom (*sm), win);
        else
        {
            const long e = qlGraph == 1 ? sm->susE : qlVal (*sm, 4), b = qlGraph == 1 ? sm->susS : sm->relS;      // left: up to the loop end, right: from the loop start
            half (48, 212, e - win / 2, win / 2); half (262, 212, b, win / 2);
            s.fill (260, 159, 1, 31, Yellow);
        }
    }
    if (sm && ! sm->pcm.empty() && qlGraph == 0 && (qsLoop || lsGraph)) { const long f = qlFrom (*sm); if (selPos >= f && selPos < f + win) s.fill (47 + (int) ((long long) (selPos - f) * 427 / win), 159, 2, 31, Green); }       // green line = the point selected for editing (manual OP-760-1 p.4-7: "The point selected for edited is indicated by a green line")
    if (sm && plMode != 0 && ! qsLoop)                                                                    // play display (film 10.12.): bar over the strip from the play start to the position, red = from Start, green = marked area
    {
        const int xa = px (plA), xb = px ((long) plPos);
        s.fill (std::min (xa, xb), 136, std::max (2, std::abs (xb - xa) + 2), 2, plMode == 1 ? Red : Green);
    }
    if (sm && qlTime >= 0)                                                                                // red marker: position under the mouse (photo: thin red line in strip and detail)
    {
        const int xs = px (qlTime); if (xs >= 33 && xs <= 448) s.fill (xs, sy0, 2, sh, Red);
        if (qlGraph == 0) { const long f = qlFrom (*sm); if (qlTime >= f && qlTime < f + win) s.fill (47 + (int) ((long long) (qlTime - f) * 427 / win), 159, 2, 31, Red); }
    }
    if (overlay == Overlay::None) { const int z = qlZone (mx, my); if (z > 0) { const auto& q = qlZt (qsLoop)[z]; s.fill (q.fx, q.fy, q.fw, 1, Magenta); s.fill (q.fx, q.fy + q.fh - 1, q.fw, 1, Magenta); s.fill (q.fx, q.fy, 2, q.fh, Magenta); s.fill (q.fx + q.fw - 2, q.fy, 2, q.fh, Magenta); } }
    // right panel: graph mode (F1), zoom X / Y / Move.L (F3)
    if (plMode != 0) { s.text (14, 32, "[", Cyan); s.text (14, 33, plDir < 0 ? "\x91" : "\x93", Cyan); s.field (14, 34, 4, std::to_string (plPct) + "%", Cyan, -1, Align::Right); s.text (14, 38, "]", Cyan); }       // film: "[<- 54%]"
    else { s.text (14, 32, "[", Cyan); s.text (14, 34, "---", Cyan); s.text (14, 38, "]", Cyan); }
    s.text (16, 32, "[", Yellow); { const bool h = overlay == Overlay::None && fh == 25; const std::string ft = sm || qsLoop ? (qlNorm ? "Norml" : "Fast") : "---"; if (h) s.field (16, 33, 5, ft, Blue, White, Align::Right); else s.text (16, qlNorm ? 33 : 34, ft, sm || qsLoop ? White : Cyan); } s.text (16, 38, "]", Yellow);       // GUESS 09.12.: Fast lit like Point; the "---" state without a sample is not seen
    auto hv = [&] (int id) { return overlay == Overlay::None && fh == id; };
    static const char* gm[3] = { "Point", "Loop", "R-Loop" };
    if (! qsLoop && ! sm) { s.text (17, 32, "[", Yellow); if (hv (20)) s.field (17, 33, 5, "---", Blue, White, Align::Right); else s.text (17, 34, "---", White); s.text (17, 38, "]", Yellow); }      // OS record 0xa1500: " --- " white       // GUESS 09.12.: Point "---" without a sample (look + hover) not seen
    else { s.text (17, 32, "[", Yellow); s.field (17, 33, 5, gm[qlGraph], hv (20) ? Blue : White, hv (20) ? White : -1, Align::Center); s.text (17, 38, "]", Yellow); }
    static const char* zx[6] = { "1", "2", "3", "4", "", "Max" }, *zy[6] = { "1", "2", "3", "4", "5", "Max" };
    const char* ax[3] = { "X", "Y", "L" };
    for (int i = 0; i < 3; ++i)
    {
        const int row = 18 + i;
        s.text (row, 32, "[", Yellow); s.text (row, 33, ax[i], Yellow); s.text (row, 34, ":", Yellow); s.text (row, 38, "]", Yellow);
        const bool h = hv (21 + i);
        const std::string v = i == 0 ? zx[qlZx] : i == 1 ? zy[qlZy] : qlNorm ? "---" : qlMoveL ? "On" : "Off";       // Norm: "L:---" (capture 10.12., Time Stretch 12.12.)
        if (! qsLoop && (! sm || ! lsGraph)) { if (h) s.field (row, 35, 3, "---", Blue, White, Align::Right); else s.text (row, 35, "---", White); }       // photos 09.12.: the "---" of X / Y / L is lit too
        else if (i == 0)                                  // photo: two arrow pairs of the ROM font (left+right arrow, then right+left arrow); the meaning is a guess (default zoom)
        {
            const int x0 = 35 * kCellW, y0 = row * kCellH; const Col c = h ? Blue : White;
            if (h) s.cellFill (row, 35, 3, 1, White);
            s.textPx (x0, y0, "\x91", c, 16); s.textPx (x0 + 8, y0, "\x93", c, 16); s.textPx (x0 + 22, y0, "\x93", c, 16); s.textPx (x0 + 34, y0, "\x91", c, 16);
        }
        else s.field (row, 35, 3, v, h ? Blue : White, h ? White : -1, Align::Right);
    }
    if (! qsLoop)                                                                              // rows 12-13 of the Sample menu page (photo)
    {
        s.text (12, 2, "Loop-Smoothing", Yellow); s.text (12, 22, "R-Loop-Smoothing", Yellow);
        s.text (13, 2, "Length", Yellow); s.text (13, 22, "Length", Yellow);
        { const bool h1 = overlay == Overlay::None && fh == 60, h2 = overlay == Overlay::None && fh == 61;
          int a0 = 0, an = 0, b0 = 0, bn = 0; long st = 1; const bool g1 = h1 && qlGroup (60, mx, a0, an, st), g2 = h2 && qlGroup (61, mx, b0, bn, st);
          const std::string t1 = sm ? std::to_string (sm->loopSm) : "-", t2 = sm ? std::to_string (sm->relSm) : "-";
          const bool l1 = h1 && mx < 15 * kCellW, l2 = h2 && mx < 35 * kCellW;                                  // pointer on the label: bar over label + gap (cols 2-14 / 22-34), value stays white (photos 16:02)
          if (l1) { s.cellFill (13, 2, 13, 1, White); s.text (13, 2, "Length", Blue); }
          if (l2) { s.cellFill (13, 22, 13, 1, White); s.text (13, 22, "Length", Blue); }
          s.field (13, 12, 7, t1, h1 && ! l1 && ! g1 ? Blue : White, h1 && ! l1 && ! g1 ? White : -1, Align::Right); s.field (13, 32, 7, t2, h2 && ! l2 && ! g2 ? Blue : White, h2 && ! l2 && ! g2 ? White : -1, Align::Right);
          if (g1) s.field (13, a0, an, po (t1).substr (po (t1).size() - (size_t) (19 - a0), (size_t) an), Blue, White, Align::Right);
          if (g2) s.field (13, b0, bn, po (t2).substr (po (t2).size() - (size_t) (39 - b0), (size_t) bn), Blue, White, Align::Right); }
    }
    if (! qsLoop)                                                                                           // photo of the Sample menu page
    {
        const bool hv = sm && mx >= 506 && mx < 630 && my >= 173 && my < 187;
        s.frame (506, 173, 124, 14, Cyan);
        if (hv) s.cellFill (22, 32, 7, 1, Cyan);                                                            // hover (capture of the user 10.12.): frame stays, the text cells (x 512-624, y 176-184) are filled cyan, text blue
        s.text (22, 32, "W.Graph", hv ? Blue : Cyan);
    }
}

bool Ui::qsData (int& pi, int& pt, int& lo, int& hi) const
{
    pi = pt = -1; lo = 21; hi = 108;
    const bool onPatch = pageId == "PatchQS" || (qsLoop && qsFrom == "PatchQS");                  // Patch Q-Sampling works on the patch shown on the Patch pages
    if (onPatch ? ! (floppy.ok || memLoaded) : (playCount() <= 0 || qsPart < 0 || qsPart >= 16)) return false;
    const auto& v = mem();
    pi = onPatch ? curPatch : part[qsPart].patch;
    if (pi < 0 || pi >= (int) v.patchKey.size() || qsNote < 21 || qsNote > 108) return false;
    pt = v.patchKey[(size_t) pi][(size_t) (qsNote - 21)];
    if (pt < 0 || pt >= (int) v.partials.size()) { pt = -1; return true; }
    int l = qsNote - 21, h = l;
    while (l > 0 && v.patchKey[(size_t) pi][(size_t) (l - 1)] == pt) --l;
    while (h < 87 && v.patchKey[(size_t) pi][(size_t) (h + 1)] == pt) ++h;
    lo = l + 21; hi = h + 21;
    return true;
}

void Ui::qsSync() const
{
    int pi, pt, lo, hi;
    if (! qsData (pi, pt, lo, hi) || pi < 0) { qsPendKey = -1; return; }
    const int key = pi * 1000 + qsNote;
    if (key == qsPendKey) return;
    qsPendKey = key; qsLo = lo; qsHi = hi; qsType = qsNote >= 21 ? (int) mem().patchInfo[(size_t) pi].type[(size_t) (qsNote - 21)] : 0;
}

int Ui::qsFieldAt (int x, int y) const
{
    if ((pageId != "PerfQS" && pageId != "PatchQS") || overlay != Overlay::None || x < 0 || y < 0 || y / kCellH != 7) return -1;
    int pi, pt, lo, hi; if (! qsData (pi, pt, lo, hi) || pt < 0) return -1;
    const int c = x / kCellW;
    return c >= 26 && c <= 28 ? 0 : c >= 30 && c <= 32 ? 1 : c >= 35 && c <= 38 ? 2 : -1;
}

void Ui::qsMoveSet()
{
    int pi, pt, lo, hi;
    if (! qsData (pi, pt, lo, hi) || pi < 0 || pt < 0) return;
    qsSync();
    auto& v = mem();
    auto& km = v.patchKey[(size_t) pi];
    for (auto& e : km) if (e == pt) e = -1;                                                       // the old area is given up (manual: moves the key points to the right position)
    for (int n = std::max (21, qsLo); n <= std::min (108, qsHi); ++n) { km[(size_t) (n - 21)] = (int16_t) pt; v.patchInfo[(size_t) pi].type[(size_t) (n - 21)] = (uint8_t) qsType; }
    if (qsNote < qsLo || qsNote > qsHi) qsNote = qsLo;                                           // the note stays on the partial
    qsPendKey = -1;
    if (onSound) onSound (std::make_shared<const DiskVolume> (v));
}

void Ui::drawPerfQS (Screen& s) const
{
    int pi, pt, lo, hi;
    const bool dat = qsData (pi, pt, lo, hi);
    const auto& v = mem();
    s.text (4, 0, "\004", Cyan);
    if (dat)
    {
        const int pn = pi + 1;
        s.text (4, 1, std::string ("[") + (pn < 10 ? "  " : pn < 100 ? " " : "") + std::to_string (pn) + "]", White);
        s.text (4, 6, pi < (int) v.patchNames.size() ? v.patchNames[(size_t) pi].substr (0, 16) : "", White);
        if (pageId == "PerfQS") { s.text (4, 26, "[", Cyan); s.text (4, 27, "Part " + std::to_string (qsPart + 1), White); s.text (4, 33, "/", Cyan);
        s.text (4, 34, "Ch " + chanStr (qsPart), White); s.text (4, 38, "]", Cyan); }
    }
    else
    {
        s.text (4, 1, "[  1]", White); s.text (4, 6, "-", White); s.text (4, 9, ":", White); s.text (4, 21, "1", White);
        if (pageId == "PerfQS") s.text (4, 26, "<Part " + std::to_string (qsPart + 1) + "/Ch " + chanStr (qsPart) + ">", White);
    }
    double usedSec = 0;      // photo: every sample of the patch rounded up to 0.1 s (2.4sec for 5 samples of 0.25-0.51 s)
    if (dat && pi < (int) v.patchKey.size())
    {
        std::set<int> used;
        for (int k = 0; k < 88; ++k) { const int q = v.patchKey[(size_t) pi][(size_t) k]; if (q >= 0 && q < (int) v.partials.size()) for (int x : v.partials[(size_t) q].smp) if (x >= 0 && x < (int) v.samples.size()) used.insert (x); }
        for (int x : used) usedSec += v.samples[(size_t) x].blocks * 0.1;
    }
    s.text (5, 1, "Used:", Cyan); s.field (5, 6, 8, dat ? timeStr (usedSec) + "sec" : "0,0sec", Cyan, -1, Align::Right); s.text (5, 15, "PG#:", Yellow); s.text (5, 21, dat ? std::to_string (pi + 1) : "1", White);
    // note row: note number, partial under the note, key range, assign type
    const DiskVolume::Partial* pa = dat && pt >= 0 ? &v.partials[(size_t) pt] : nullptr;
    s.text (7, 0, "\004", Cyan); s.text (7, 1, "[" + noteName (qsNote) + "]", White);
    if (pa) { s.field (7, 6, 3, std::to_string (pt + 1), White, -1, Align::Right); s.text (7, 9, pa->name, White); }
    else { s.text (7, 6, "--", White); s.text (7, 9, "------Off-------", White); }
    qsSync();
    { const int hf = qsFieldAt (mx, my); static const int c0[3] = { 26, 30, 35 }, w[3] = { 3, 3, 4 };      // L.P / U.P / Type: editable, then F2 MoveSet; hover white cells, blue text (as the other value fields)
      if (hf >= 0) s.cellFill (7, c0[hf], w[hf], 1, White);
      s.text (7, 26, noteName (qsLo), hf == 0 ? Blue : White); s.text (7, 30, noteName (qsHi), hf == 1 ? Blue : White);
      s.text (7, 35, qsType == 0 ? "Poly" : qsType == 1 ? "Mono" : "Exc" + std::to_string (qsType - 1), hf == 2 ? Blue : White); }
    (void) lo; (void) hi;
    int sl = 0; if (pa) while (sl < 3 && pa->smp[sl] < 0) ++sl;
    const DiskVolume::Smp* sm = pa && pa->smp[sl] >= 0 && pa->smp[sl] < (int) v.samples.size() ? &v.samples[(size_t) pa->smp[sl]] : nullptr;
    auto val = [&] (int row, int col, const std::string& t) { s.field (row, col, 4, pa ? t : "-", White, -1, Align::Right); };
    static const char* fm[4] = { "Off", "LPF", "BPF", "HPF" };
    if (pa)
    {
        const int tn = pa->tune[sl], co = (tn - (tn % 100)) / 100, fi = tn % 100;
        val (10, 8, "Norm"); val (11, 8, std::to_string (co)); val (12, 8, std::to_string (fi));              // K.F "Norm" is a guess
        val (10, 21, fm[std::max (0, std::min (3, pa->tvfMode + 1))]); val (11, 21, std::to_string (pa->tvfCut)); val (12, 21, std::to_string (pa->tvfRes));
        val (10, 34, std::to_string (pa->level)); val (11, 34, std::to_string (pa->tvaT[3]));
        s.textPx (35 * kCellW, 12 * kCellH, std::to_string (pa->tvaCurve) + ",/", White, kCellW);      // photo: "2,/" (meaning of ",/" unknown), the comma takes a whole cell
    }
    else for (int r = 10; r < 13; ++r) { val (r, 8, "-"); val (r, 21, "-"); val (r, 34, "-"); }
    s.text (14, 1, "Start", Cyan);
    s.field (14, 10, 8, sm ? "0" : "-", White, -1, Align::Right);
    s.field (15, 10, 8, sm ? std::to_string (sm->susS) : "-", White, -1, Align::Right);
    s.field (16, 10, 8, sm ? std::to_string (sm->susE) : "-", White, -1, Align::Right);
    s.field (14, 31, 7, sm ? (sm->loopMode == 2 ? "OneShot" : "Forward") : "--------", White, -1, Align::Right);
    s.field (15, 31, 7, sm ? noteName (sm->key) : "-", White, -1, Align::Right);
    s.field (16, 31, 7, "Unlock", White, -1, Align::Right);
    s.text (17, 30, "[", Cyan); s.text (17, 37, "]", Cyan);
    if (sm) s.text (17, 32, "Mono", Cyan);                                                                      // sample type: only "Mono" seen in the photo
    drawKeyboard (s);
    drawKeys (s, { "Smpling", "MoveSet", qsMidi ? "\001MIDISel" : "\001MIDIOff", sm ? "Loop" : "---", pageId == "PerfQS" ? "Exit" : "---" });
}

void Ui::drawPartialQS (Screen& s) const
{
    const bool have = partOk();
    const int n = have ? (int) mem().partials.size() : 0;
    const int pn = have ? std::max (0, std::min (n, curPartial)) : 0;
    const DiskVolume::Partial* pa = have && pn < n ? &mem().partials[(size_t) pn] : nullptr;
    const bool hov = onPartialName (mx, my) && have;
    const Col tc = hov ? Black : Cyan, nc = hov ? Black : White;
    if (hov) s.cellFill (4, 0, 22, 1, White);
    const std::string num = std::to_string (pn + 1);
    s.text (4, 0, "\004", tc); s.text (4, 1, "[" + std::string (3 - std::min<size_t> (3, num.size()), ' ') + num + "]", hov ? tc : White); smpNumHover (s, num);
    if (pa) s.text (4, 6, pa->name, nc); else { s.text (4, 6, "-", tc); s.text (4, 9, ":", tc); }
    if (! pa) s.text (4, 20, num, White);
    double sec = 0;
    if (pa) { bool seen[4] = {}; for (int k = 0; k < 4; ++k) { bool dup = false; for (int j = 0; j < k; ++j) if (pa->smp[j] == pa->smp[k]) dup = true; if (pa->smp[k] >= 0 && ! dup && pa->smp[k] < (int) mem().samples.size()) sec += mem().samples[(size_t) pa->smp[k]].blocks * 0.1; (void) seen; } }
    s.text (5, 1, "Used:", Cyan); s.text (5, 9, timeStr (sec) + "sec", Cyan);
    for (int k = 0; k < 4; ++k)
    {
        const int r = 8 + k, q = pa ? pa->smp[k] : -1;
        if (q >= 0 && q < (int) mem().samples.size())
        {
            const auto& sm = mem().samples[(size_t) q];
            sampleNo (s, r, 6, 3, q + 1, Cyan); s.text (r, 9, sm.name, Cyan);
            s.field (r, 27, 6, timeStr (sm.sec) + "sec", Cyan, -1, Align::Right); s.text (r, 34, noteName (sm.key), Cyan);
        }
        else if (pa) { s.text (r, 6, "--", Cyan); s.text (r, 9, "------Off-------", Cyan); s.field (r, 27, 6, "-sec", Cyan, -1, Align::Right); s.text (r, 34, "-", Cyan); }      // photo: empty slot
    }
    const int f = envFieldAt (mx, my);
    auto val = [&] (int row, int col, int w, int id, const std::string& t)
    {
        const bool h = f == id && id >= 0;
        s.field (row, col, w, pa ? t : "-", h ? Black : White, h ? White : -1, Align::Right);
    };
    int sl = 0; if (pa) while (sl < 3 && pa->smp[sl] < 0) ++sl;
    const int tn = pa ? pa->tune[sl] : 0, co = (tn - (tn % 100)) / 100, fi = tn % 100;
    static const char* fm[4] = { "Off", "LPF", "BPF", "HPF" };
    val (14, 8, 4, 70, pa ? (pa->kf[sl] == 8 ? "Norm" : pa->kf[sl] == 0 ? "Off" : std::to_string (pa->kf[sl]) + "/8") : "-"); val (15, 8, 4, 71, std::to_string (co)); val (16, 8, 4, 72, std::to_string (fi));
    if (pa) val (14, 21, 4, 73, fm[std::max (0, std::min (3, pa->tvfMode + 1))]); else val (14, 21, 4, 73, "-");
    val (15, 21, 4, 74, pa ? std::to_string (pa->tvfCut) : ""); val (16, 21, 4, 75, pa ? std::to_string (pa->tvfRes) : "");
    val (14, 34, 4, 76, pa ? std::to_string (pa->level) : ""); val (15, 34, 4, 77, pa ? std::to_string (pa->tvaT[3]) : ""); val (16, 34, 4, 78, pa ? "   " : "");
    if (pa) s.textPx (35 * kCellW, 16 * kCellH, std::to_string (pa->tvaCurve) + ",/", f == 78 ? Black : White, kCellW);      // photo: "2,/", every character incl. the comma takes a whole cell
    const DiskVolume::Smp* sm = pa && pa->smp[sl] >= 0 && pa->smp[sl] < (int) mem().samples.size() ? &mem().samples[(size_t) pa->smp[sl]] : nullptr;
    s.text (18, 1, "Start", Cyan);
    s.field (18, 10, 8, sm ? "0" : "-", White, -1, Align::Right); s.field (19, 10, 8, sm ? std::to_string (sm->susS) : "-", White, -1, Align::Right); s.field (20, 10, 8, sm ? std::to_string (sm->susE) : "-", White, -1, Align::Right);
    s.field (18, 31, 7, sm ? (sm->loopMode == 2 ? "OneShot" : "Forward") : "--------", White, -1, Align::Right);
    s.field (19, 31, 7, sm ? noteName (sm->key) : "-", White, -1, Align::Right);
    s.field (20, 31, 7, "Unlock", White, -1, Align::Right);
    s.text (21, 21, "E.Mode", Cyan); s.text (21, 30, "[", Cyan);       // OS record 0x9c896: E.Mode cyan (as on Perform Q-Sampling, photo) s.text (21, 37, "]", Cyan);
    if (sm) s.text (21, 32, "Mono", Cyan);                                                         // photo: "[ Mono ]"
    if (sm) drawKeys (s, { "Smpling", "---", "---", "Loop", "---" });
}

// header of the Patch pages: patch number + name (hover: inverted), Used, PG#
void Ui::drawPatchHead (Screen& s) const
{
    const bool have = patchHave();
    std::string name; int pi = 0, pg = 0;
    if (have)
    {
        const auto& v = mem();
        pi = std::max (0, std::min ((int) v.patchInfo.size() - 1, curPatch));
        if (pi < (int) v.patchNames.size()) name = v.patchNames[(size_t) pi];
        pg = pi < (int) v.patchPc.size() ? v.patchPc[(size_t) pi] : 0;
    }
    const bool hov = have && onPartialName (mx, my);
    const Col tc = hov ? Blue : Cyan, nc = hov ? Blue : White;                       // photo: the bar starts after the document symbol, text dark blue
    if (hov) s.cellFill (4, 1, 21, 1, White);
    const std::string num = std::to_string (pi + 1);
    s.text (4, 0, "\004", Cyan);
    s.text (4, 1, "[" + std::string (3 - std::min<size_t> (3, num.size()), ' ') + num + "]", hov ? tc : White); smpNumHover (s, num);
    if (name.empty()) s.text (4, 6, "-", tc); else s.text (4, 6, name, nc);
    double sec = 0;
    if (have)
    {
        const auto& v = mem(); bool used[4096] = {};
        for (size_t k = 0; k < 88 && (size_t) pi < v.patchKey.size(); ++k)                  // time of the samples of the partials played by this patch
        {
            const int pa = v.patchKey[(size_t) pi][k];
            if (pa < 0 || pa >= (int) v.partials.size()) continue;
            for (int m = 0; m < 4; ++m) { const int sm = v.partials[(size_t) pa].smp[m]; if (sm >= 0 && sm < 4096 && ! used[sm]) { used[sm] = true; sec += v.samples[(size_t) sm].blocks * 0.1; } }
        }
    }
    const std::string us = timeStr (sec);
    s.text (5, 1, "Used:", Cyan); s.field (5, 6, 8, us + "sec", Cyan, -1, Align::Right);      // right aligned up to col 13 (photo "2,4sec"); 3-digit seconds no longer run into PG#
    s.text (5, 15, "PG#:", Yellow); s.text (5, 21, std::to_string (pg + 1), White);
}

// Patch Common (layout measured on a screenshot of a real S-760): header, values right-aligned up to column 19, sliders and value lists in the Information column.
// Colours of values / sliders and the exact place of the numbers in rows 4 and 5 were judged from a dimmed photo.
void Ui::drawPatchCommon (Screen& s) const
{
    const bool have = patchHave();
    DiskVolume::PatchInfo q;
    std::string name; int pi = 0, pg = 0;
    if (have)
    {
        const auto& v = mem();
        pi = std::max (0, std::min ((int) v.patchInfo.size() - 1, curPatch));
        q = v.patchInfo[(size_t) pi];
        if (pi < (int) v.patchNames.size()) name = v.patchNames[(size_t) pi];
        pg = pi < (int) v.patchPc.size() ? v.patchPc[(size_t) pi] : 0;
    }
    drawPatchHead (s);
    static const char* outN[13] = { "A", "B", "C", "D", "1", "2", "3", "4", "5", "6", "7", "8", "-P-" };
    const bool ctl = pageId == "PatchControl";
    static const char* labC[5] = { "SMT Ctrl Sel", "SMT Ctrl Sens", "Ctrl Select", "Bend Up", "Bend Down" };
    static const char* labP[16] = { "Patch Level", "Panning", "Output Assign", "Priority", "Octave Shift", "Coarse Tune", "Fine   Tune", "Analog Feel", "", "1Shot Mode", "", "Cutoff  Offset", "Reso    Offset", "Attack  Offset", "Release Offset", "V-Sens  Offset" };
    const int f = envFieldAt (mx, my);                                                       // hovered field: its row is shown inverted (label and value)
    int hr = -1;
    if (f >= 0 && f < 30 && f != 14) hr = my / kCellH;
    if (hr >= 7)
    {
        const char* lb = ctl ? (hr == 7 ? labC[0] : hr >= 9 && hr <= 12 ? labC[hr - 8] : "") : (hr <= 22 ? labP[hr - 7] : "");
        s.cellFill (hr, 1, 19, 1, White); s.text (hr, 1, lb, Blue);
    }
    auto val = [&] (int row, const std::string& t) { if (row == hr) s.field (row, 15, 5, t, Blue, -1, Align::Right); else s.field (row, 14, 6, t, White, -1, Align::Right); };
    auto sgn = [] (int x) { return std::to_string (x); };
    auto slider = [&] (int row, int x, int range, bool bip) { partSlider (s, row, x, range, bip, Yellow, sliderDrag >= 0 && sliderAt (400, row * 8 + 2) == sliderDrag); };
    if (! ctl)
    {
        val (7, sgn (q.level)); val (8, q.pan < 0 ? "L" + sgn (-q.pan) : q.pan > 0 ? "R" + sgn (q.pan) : "0"); val (9, outN[std::max (0, std::min (12, q.outA))]);
        val (10, q.prio ? "On" : "Off"); val (11, sgn (q.octave)); val (12, sgn (q.coarse)); val (13, sgn (q.fine));
        val (14, sgn (q.analog)); val (16, q.oneShot ? "On" : "Off"); val (18, sgn (q.cutoff)); val (19, sgn (q.reso));
        val (20, sgn (q.attack)); val (21, sgn (q.release)); val (22, sgn (q.vsens));
        for (const auto& hl : { std::pair<int, const char*> { 9, "[A~D,1~8,-P-]" }, { 10, "[Off,On]" }, { 11, "[-2,-1,0,+1,+2]" }, { 16, "[Off,On]" } }) s.textPx (21 * kCellW, hl.first * kCellH, hl.second, Cyan, kCellW);      // photo: every comma takes a whole cell
        slider (7, q.level, 127, false); slider (8, q.pan, 32, true); slider (12, q.coarse, 48, true); slider (13, q.fine, 50, true); slider (14, q.analog, 127, false);
        slider (18, q.cutoff, 63, true); slider (19, q.reso, 63, true); slider (20, q.attack, 63, true); slider (21, q.release, 63, true); slider (22, q.vsens, 63, true);
        return;
    }
    static const char* smN[5] = { "Off", "Bend", "A.T", "Mod", "Ctrl" };
    val (7, smN[std::max (0, std::min (4, q.smtSel + 1))]); val (9, sgn (q.smtSens)); val (10, sgn (q.ctrlSel)); val (11, sgn (q.bendUp)); val (12, sgn (q.bendDown));
    s.textPx (21 * kCellW, 7 * kCellH, "[Off,Bend,A.T", Cyan, kCellW); s.textPx (31 * kCellW, 8 * kCellH, "Mod,Ctrl]", Cyan, kCellW);      // OS record 0x98804; every comma one cell (as Patch Common, photo)
    static const char* ccN[96] = {};
    std::string cn;
    switch (q.ctrlSel) { case 2: cn = "Breath Control"; break; case 4: cn = "Foot Control"; break; case 5: cn = "Portamento Time"; break; case 7: cn = "Volume"; break;
                         case 8: cn = "Balance"; break; case 10: cn = "Panpot"; break; case 11: cn = "Expression"; break; default: cn = "Control #" + sgn (q.ctrlSel); }
    (void) ccN;
    s.text (10, 21, "[" + cn + "]", Cyan);
    slider (9, q.smtSens, 63, true); slider (11, q.bendUp, 48, false); slider (12, q.bendDown, 48, false);
    static const int mrow[8] = { 15, 16, 17, 18, 20, 21, 22, 23 };
    for (int m = 0; m < 8; ++m) for (int c = 0; c < 4; ++c)
    {
        const bool h = DiskVolume::kCtlOff[m][c] && f == 30 + m * 4 + c;                                 // hovered value: white cells, blue digits (GUESS 14.12.: like the other value fields, no photo of this hover)
        s.field (mrow[m], 21 + 5 * c, 3, DiskVolume::kCtlOff[m][c] ? sgn (q.ctl[m][c]) : "-", h ? Blue : White, h ? (int) White : -1, Align::Right);   // capture 14.12. 11:31: the values are white
    }
}

// frame of a graph area: 1 px white outline, black inside
static void graphBox (Screen& s, int x, int y, int w, int h) { s.fill (x, y, w, h, White); s.fill (x + 2, y + 1, w - 4, h - 2, Black); }

// Sample > Truncate: header like the other sample pages, From / To with fades, [New Length], three wave boxes (overview, strip, detail) and the right panel; geometry measured on a photo
// of the real unit (empty state: no sample selected). Functions (cutting the sample) are not built yet.
// wave windows of the sample edit pages (logical pixels, 1 px frames, olive = Yellow). kind 0: Truncate / Cut / Area Erase (overview 113-124); kind 1: Bit Convert / Time Stretch
// (overview 4 px lower, strip 4 px higher); kind 2: Combine / Mixing / Insert (two overview + strip + zoom groups, 40 px apart, strip ends at 151). dy: shift of a group (kind 2).
static void sampleGraphs (Screen& s, int kind, int dy)
{
    if (kind == 2)
    {
        for (int g = 0; g < 2; ++g)
        {
            const int d = g * 40;
            s.fill (30, 113 + d, 465, 1, Yellow); s.fill (30, 124 + d, 465, 1, Yellow); s.fill (30, 113 + d, 2, 12, Yellow); s.fill (493, 113 + d, 2, 12, Yellow);   // overview
            s.fill (32, 114 + d, 461, 10, Black);
            s.fill (30, 126 + d, 465, 1, Yellow); s.fill (30, 151 + d, 465, 1, Yellow); s.fill (30, 126 + d, 2, 26, Yellow); s.fill (493, 126 + d, 2, 26, Yellow);   // strip
            s.fill (32, 127 + d, 461, 3, Black); s.fill (30, 130 + d, 465, 2, Yellow); s.fill (32, 132 + d, 461, 19, Black);
            s.fill (11, 131 + d, 14, 1, Yellow); s.fill (10, 131 + d, 2, 21, Yellow); s.fill (23, 132 + d, 2, 20, Yellow); s.fill (10, 151 + d, 15, 1, Yellow); s.fill (12, 132 + d, 11, 19, Black);   // zoom box
        }
        return;
    }
    if (kind == 1)
    {
        s.fill (30, 113, 465, 1, Yellow); s.fill (30, 120, 465, 1, Yellow); s.fill (30, 113, 2, 8, Yellow); s.fill (493, 113, 2, 8, Yellow);                     // overview (short)
        s.fill (32, 114, 461, 6, Black); s.fill (32, 114, 2, 5, Cyan);
        s.fill (30, 122, 465, 1, Yellow); s.fill (30, 153, 465, 1, Yellow); s.fill (30, 122, 2, 32, Yellow); s.fill (493, 122, 2, 32, Yellow);                   // strip
        s.fill (32, 123, 461, 3, Black); s.fill (30, 126, 465, 2, Yellow); s.fill (32, 128, 461, 25, Black);
        s.fill (11, 127, 14, 1, Yellow); s.fill (10, 127, 2, 27, Yellow); s.fill (23, 128, 2, 26, Yellow); s.fill (10, 153, 15, 1, Yellow); s.fill (12, 128, 11, 25, Black);   // zoom box
    }
    else
    {
        s.fill (30, 113, 465, 1, Yellow); s.fill (30, 124, 465, 1, Yellow); s.fill (30, 113, 2, 12, Yellow); s.fill (493, 113, 2, 12, Yellow);      // overview (same as Sampling Loop)
    s.fill (32, 114, 461, 10, Black); s.fill (32, 114, 2, 8, Cyan);                                                                   // marker of From / To (empty: a bar at the start)
        s.fill (30, 126, 465, 1, Yellow); s.fill (30, 153, 465, 1, Yellow); s.fill (30, 126, 2, 28, Yellow); s.fill (493, 126, 2, 28, Yellow);   // strip (same as Sampling Loop)
        s.fill (32, 127, 461, 3, Black); s.fill (30, 130, 465, 2, Yellow); s.fill (32, 132, 461, 21, Black);
        s.fill (11, 131, 14, 1, Yellow); s.fill (10, 131, 2, 23, Yellow); s.fill (23, 132, 2, 22, Yellow); s.fill (10, 153, 15, 1, Yellow); s.fill (12, 132, 11, 21, Black);   // zoom box left of the strip
        s.fill (11, 158, 14, 1, Yellow); s.fill (10, 158, 2, 33, Yellow); s.fill (23, 159, 2, 32, Yellow); s.fill (10, 190, 15, 1, Yellow); s.fill (12, 159, 11, 31, Black);       // detail: boxes left
    }
    // detail (shared)
    s.fill (30, 158, 465, 1, Yellow); s.fill (30, 190, 465, 1, Yellow); s.fill (30, 159, 2, 31, Yellow); s.fill (493, 159, 2, 31, Yellow); s.fill (32, 159, 461, 31, Black);
    s.fill (46, 155, 429, 1, Yellow); s.fill (46, 157, 429, 1, Yellow); s.fill (46, 155, 2, 3, Yellow); s.fill (473, 155, 2, 3, Yellow);
    s.fill (44, 159, 3, 31, Yellow); s.fill (478, 159, 3, 31, Yellow); s.fill (474, 159, 1, 31, Yellow);
    s.fill (11, 158, 14, 1, Yellow); s.fill (10, 158, 2, 33, Yellow); s.fill (23, 159, 2, 32, Yellow); s.fill (10, 190, 15, 1, Yellow); s.fill (12, 159, 11, 31, Black);
}

// header of the sample edit pages (rows 4-5): sample slot, name, Orig Key, Length, Rate
void Ui::drawSampHead (Screen& s) const
{
    const int slot = smpTarget >= 0 ? smpTarget : freeSlotIdx();
    const bool filled = slotFilled (slot);
    const DiskVolume::Smp* sm = filled ? &mem().samples[(size_t) slot] : nullptr;
    static const char* kRate[8] = { "48", "44.1", "24", "22.05", "30", "15", "32", "16" };
    const int n = slot + 1;
    const bool hovN = onSampName (mx, my);                                                  // 09.12.: the sample line is lit like on the Loop page (bar cells 1-21, text blue)
    const Col hc = hovN ? Blue : White;
    if (hovN) s.cellFill (4, 1, 21, 1, White);
    s.text (4, 0, "\004", Cyan);
    s.text (4, 1, std::string ("[") + (n < 10 ? "  " : n < 100 ? " " : "") + std::to_string (n) + "]", hc); smpNumHover (s, std::to_string (n));
    if (sm) s.text (4, 6, sm->name.substr (0, 16), hc);
    else { s.text (4, 6, "-", hc); s.text (4, 9, ":", hc); s.field (4, 19, 3, std::to_string (n), hc, hovN ? (int) White : -1, Align::Right); }
    { const bool hk = onOrigKey (mx, my); if (hk) s.cellFill (4, 26, 13, 1, White);
      s.text (4, 26, "Orig Key:", hk ? Blue : Yellow); s.field (4, 35, 4, sm ? noteName (sm->key) : "---", hk ? Blue : White, -1, Align::Right); }
    s.text (5, 1, "Length:", Cyan);
    if (sm) s.text (5, 10, timeStr (sm->blocks / 10.0) + "sec/" + timeStr (std::floor (freeSec() * 10.0 + 1e-6) / 10.0) + "sec", Cyan);
    else { s.text (5, 9, "--", White); s.text (5, 12, "sec/" + timeStr (std::floor (freeSec() * 10.0 + 1e-6) / 10.0) + "sec", Cyan); }
    s.text (5, 26, "Rate:", Cyan);
    if (sm) s.field (5, 31, 8, std::string (kRate[sm->fcode & 7]) + "KHz", Cyan, -1, Align::Right);       // colour check 12.12. (Time Stretch capture 12:53, like the Loop page): the rate value is cyan
    else { s.text (5, 32, "---", Cyan); s.text (5, 36, "KHz", Cyan); }
}

static void tsDetailPlot (Screen& s, const std::vector<int16_t>& pcm, long start, int x0, int x1, int zeroY, int half, int zy, long endMark, int strideOv, bool norm = false, long lvPos = -1);

void Ui::drawTruncate (Screen& s) const
{
    drawSampHead (s);
    const auto* sm = loopSample() >= 0 ? &mem().samples[(size_t) loopSample()] : nullptr;
    if (sm && (trSearch || tsSearch)) return;                                                                               // the Search / W.Graph screen is drawn by drawSampleOp
    if (! sm)
    {
    // From / To: arrow = the point that is edited, short dash = the value field, bracket = the point type of F1
    for (int r = 0; r < 4; ++r) s.text (7 + r, 27, "-", White);
    s.text (7, 3, "\x93", Cyan); s.text (9, 3, "\x93", Cyan);
    s.text (7, 31, "---", Cyan); s.text (9, 31, "---", Cyan);
    s.text (13, 10, "[New Length: --- sec]", Cyan);
    sampleGraphs (s, 0, 0);
    // right panel
    s.text (14, 32, "[", Cyan); s.text (14, 34, "---", Cyan); s.text (14, 38, "]", Cyan);
    s.text (16, 32, "[", Yellow); s.text (16, 34, "---", White); s.text (16, 38, "]", Yellow);
    static const char* ax[3] = { "X", "Y", "L" };
    for (int i = 0; i < 3; ++i) { const int row = 18 + i; s.text (row, 32, "[", Yellow); s.text (row, 33, ax[i], Yellow); s.text (row, 34, ":", Yellow); s.text (row, 35, "---", White); s.text (row, 38, "]", Yellow); }
    s.frame (506, 173, 124, 14, Cyan);                                                  // same frame as the Loop Mode box of the Sampling page
    s.text (22, 32, "W.Graph", Cyan);
    return;
    }
    const long words = std::max (1L, sm->blocks * 4608L), n = (long) sm->pcm.size(), end = sm->susE, to = trTo >= 0 ? trTo : end;
    s.text (7, 3, "\x93", trSel == 0 ? Red : Cyan); s.text (9, 3, "\x93", trSel == 1 ? Red : Cyan);                           // red = the point that is edited
    const long vals[4] = { trFrom, trFF, to, trTF };
    for (int i = 0; i < 4; ++i) s.field (7 + i, 18, 10, std::to_string (vals[i]), White, -1, Align::Right);
    { int hr = 0, hc = 0, hn = 0; long hs = 1; if (trGroup (mx, my, hr, hc, hn, hs)) { if (hc == 4) trLabelBar (s, hr); else { const std::string v = std::to_string (vals[hr - 7]); s.field (hr, hc, hn, po (v).substr (po (v).size() - (size_t) (28 - hc), (size_t) hn), Blue, White, Align::Right); } } }       // photo 5af9e451: pair under the pointer inverse
    for (int r : { 7, 9 })                                                                                                   // point type of F1: Start / End or free (***)
    {
        const bool st = r == 7 ? trFrom == 0 : to >= end;
        s.text (r, 29, "[", Yellow); s.text (r, 35, "]", Yellow);
        if (st) s.text (r, r == 7 ? 30 : 31, r == 7 ? "Start" : "End", Cyan); else s.text (r, 31, "***", Cyan);
    }
    const long len = std::max (0L, to - trFrom), nb = (len + 4607) / 4608;
    if (pageId == "Truncate") { s.text (13, 10, "[New Length:", Cyan); s.field (13, 24, 6, timeStr (nb / 10.0) + "sec", Cyan, -1, Align::Right); s.text (13, 30, "]", Cyan); }
    drawTsWave (s, sm, 10.0 / 32768.0);                                                                                  // wave area like Time Stretch / Loop (Rule 5); strip scale of the photo (= firmware rule: value * 21 rows / 65535)
    {   // overview: From-Fade block rows 114-119 with a dark slit (row 118), To-Fade block rows 120-122 with a dark row 121 (photos 5af9e451, e2f74a95; capture Mixing 13.12. 11:45); inside the box 113-124
        const double spc = (double) words / wg().cols; auto px = [&] (long pos) { return std::min (491, 32 + 2 * (int) ((double) pos / spc)); };
        const int x0 = px (trFrom), x1 = std::max (x0 + 2, px (to));
        if (trFF > 0) { const int w = std::max (2, std::min (493 - x0, px (trFrom + trFF) - x0)); s.fill (x0, 114, w, 6, Cyan); if (w > 4) s.fill (x0 + 2, 118, w - 4, 1, Black); }
        if (trTF > 0) { const int w = std::max (2, std::min (x1 - 32, x1 - px (to - trTF))); s.fill (x1 - w, 120, w, 3, Cyan); if (w > 4) s.fill (x1 - w + 2, 121, w - 4, 1, Black); }
    }
    (void) n;
}

// Sample edit pages in their empty state (no sample selected), measured on photos of a real S-760: labels come from the OS page skeleton, values / arrows / wave windows are added here.
// Functions are not built yet.
bool Ui::isSampleOpPage() const
{
    return pageId == "AreaErase" || pageId == "CutSplice" || pageId == "BitConvert" || pageId == "TimeStretch" || pageId == "RateConvert" || pageId == "CompExpand"
        || ((pageId == "Truncate" || pageId == "AreaErase") && (trSearch || tsSearch)) || pageId == "DigitalFilter" || pageId == "Combine" || pageId == "Mixing" || pageId == "Insert" || pageId == "AutoTrunNorm";
}

// "X:" value of the Zoom field (photo 0dbfcb7a): two 11 x 7 pixel symbols, a double arrow and two arrow heads pointing at each other (1 screen pixel = 2 x 1 logical pixels)
static void tsZoomIcons (Screen& s, int x, int y0, Col col)
{
    static const char* a[7] = { "...#...#...", "..##...##..", ".#########.", "###########", ".#########.", "..##...##..", "...#...#..." };
    static const char* b[7] = { "..#.....#..", "..##...##..", "####.#.####", "####...####", "####.#.####", "..##...##..", "..#.....#.." };
    static const char* c2[7] = { "..#.....#..", "..##...##..", "#####.#####", "###########", "#####.#####", "..##...##..", "..#.....#.." };
    (void) b;
    for (int r = 0; r < 7; ++r)
        for (int k = 0; k < 11; ++k)
        {
            if (a[r][k] == '#') s.fill (x + 2 * k, y0 + r, 2, 1, col);
            if (c2[r][k] == '#') s.fill (x + 24 + 2 * k, y0 + r, 2, 1, col);
        }
}

// Time Stretch detail curve: one word per screen pixel from word "start", y scaled so that the largest word of the sample reaches 0.9 of the half height (Y: Max, fit of photo 2e73d496)
static void tsDetailPlot (Screen& s, const std::vector<int16_t>& pcm, long start, int x0, int x1, int zeroY, int half, int zy, long endMark, int strideOv, bool norm, long lvPos)
{
    int mx = 1; for (auto v : pcm) mx = std::max<int> (mx, std::abs ((int) v));
    // Y:Max = peak of the sample at 0.9 of the half height; Y:1..5 = fixed gains, 5 = half height at 16384, every step down doubles (photos 045c966c..717f1491: GAIN GUESSED)
    const double k = zy == 0 ? std::round (half * 0.9) / (double) mx : (double) half / 16384.0 * (double) (1 << (5 - zy));
    // Move.L = On (lvPos >= 0): the level of the current point lies on the centre line "as far as possible" (manual Advanced p.3-67; captures 12.12. 13:39-13:41: shift doubles from Y:4 to Y:3); not with Y:Max
    double off = 0.0;
    if (lvPos >= 0 && lvPos < (long) pcm.size() && zy != 0) { const double lim = std::max (0.0, 32768.0 - half / k); off = std::max (-lim, std::min (lim, (double) pcm[(size_t) lvPos])); }      // GUESS 12.12.: "as far as possible" = the shown window stays inside the full level range
    auto val = [&] (long p) { return (double) pcm[(size_t) p] - off; };
    const int stride = strideOv > 0 ? strideOv : (zy == 0 ? 1 : 11);                                                                                    // numbered Y: ~11 words per pixel as bars (window ~2260 words, GUESSED from the overview window)
    const int top = zeroY - half, bot = zeroY + half;
    if (stride == 1 || ! norm)                                                                               // one word per column (or [Fast]: the data thinned out to one word per column, manual OP-760-1 p.4-8): drawn as one line like the device firmware (waveLineCols)
    {
        const int nc = std::min (300, (x1 - x0 + 1) / 2); int lo[300], hi[300], fi[300]; bool vd[300];
        for (int i = 0; i < nc; ++i)
        {
            const long p = start + (long) i * stride, n = (long) pcm.size(); vd[i] = p >= 0 && p < n;
            const int y = vd[i] ? std::max (top, std::min (bot, zeroY - (int) std::lround (val (p) * k))) : zeroY;
            fi[i] = lo[i] = hi[i] = y; if (! vd[i]) { lo[i] = 999; hi[i] = -999; }
        }
        waveLineCols (fi, vd, nc, lo, hi);
        for (int i = 0; i < nc; ++i)
        {
            if (! vd[i]) continue;
            int ya = std::max (top, lo[i]), yb = std::min (bot, hi[i]); if (norm) { ya = std::min (ya, zeroY); yb = std::max (yb, zeroY); }      // [Norml]: filled from the centre line (like Loop & Smoothing)
            s.fill (x0 + 2 * i, ya, std::min (2, x1 - (x0 + 2 * i)), yb - ya + 1, White);
            if (endMark >= 0 && endMark >= start + (long) i * stride && endMark < start + (long) (i + 1) * stride) s.fill (x0 + 2 * i, top, 2, zeroY - top, White);
        }
        return;
    }
    int prev = zeroY; bool have = false;
    for (int x = x0, i = 0; x < x1; x += 2, ++i)
    {
        const long p0 = start + (long) i * stride; const long n = (long) pcm.size();
        int lo = 0, hi = 0; bool any = false, past = p0 >= n;
        for (long p = p0; p < p0 + stride && p < n; ++p) if (p >= 0) { const int v = (int) std::lround (val (p)); if (! any) lo = hi = v; lo = std::min (lo, v); hi = std::max (hi, v); any = true; }
        if (! any && ! (past && p0 >= 0)) { have = false; continue; }
        int ya = zeroY - (int) std::lround (hi * k), yb = zeroY - (int) std::lround (lo * k);               // ya top, yb bottom
        if (stride == 1) { const int y = ya; const int a = have ? std::min (y, prev) : y, b = have ? std::max (y, prev) : y; ya = a; yb = b; prev = y; have = true; }
        ya = std::max (top, std::min (bot, ya)); yb = std::max (top, std::min (bot, yb));
        s.fill (x, ya, std::min (2, x1 - x), yb - ya + 1, White);
        if (endMark >= 0 && endMark >= p0 && endMark < p0 + stride) s.fill (x, top, 2, zeroY - top, White);
    }
}

void Ui::drawSampleOp (Screen& s) const
{
    const std::string rem = "363,8sec";
    auto dash = [&] (int row, int col, int n, Col k = White) { s.text (row, col, std::string ((size_t) n, '-'), k); };
    auto panel = [&] (bool xyl)
    {
        s.text (14, 32, "[", Cyan); s.text (14, 34, "---", Cyan); s.text (14, 38, "]", Cyan);
        s.text (16, 32, "[", Yellow); s.text (16, 34, "---", White); s.text (16, 38, "]", Yellow);
        static const char* ax[3] = { "X", "Y", "L" };
        if (xyl) for (int i = 0; i < 3; ++i) { const int row = 18 + i; s.text (row, 32, "[", Yellow); s.text (row, 33, ax[i], Yellow); s.text (row, 34, ":", Yellow); s.text (row, 35, "---", White); s.text (row, 38, "]", Yellow); }
        s.frame (506, 173, 124, 14, Cyan); s.text (22, 32, "W.Graph", Cyan);
    };
    auto box1 = [&] (int x0, int y0, int x1, int y1) { s.fill (x0, y0, x1 - x0 + 2, y1 - y0 + 1, Black); };
    auto frame1 = [&] (int x0, int y0, int x1, int y1) { s.fill (x0, y0, x1 - x0 + 2, 1, Yellow); s.fill (x0, y1, x1 - x0 + 2, 1, Yellow); s.fill (x0, y0, 2, y1 - y0 + 1, Yellow); s.fill (x1, y0, 2, y1 - y0 + 1, Yellow); };
    if ((pageId == "Insert" || pageId == "Mixing" || pageId == "Combine") && ! tsSearch && loopSample() >= 0)                             // photos 20995486 (Insert), 8b9ec49d (Mixing), 89dc47c5 (Combine): Destin / Source1 / Source2 with the wave windows of both sources
    {
        static const char* kRate[8] = { "48", "44.1", "24", "22.05", "30", "15", "32", "16" };
        const int dest = loopSample(), s1 = inSlot1(), s2 = inSlot2();                                                          // Source1 = Destin, Source2 = first sample (GUESSED defaults), both selectable by the name line
        auto head = [&] (int row, const char* lb, int slot)
        {
            const auto& m = mem().samples[(size_t) slot]; const int n1 = slot + 1;
            s.text (row, 0, "\004", Cyan); s.text (row, 1, lb, Yellow);
            s.text (row, 9, std::string ("[") + (n1 < 10 ? "  " : n1 < 100 ? " " : "") + std::to_string (n1) + "]", White); s.text (row, 14, m.name.substr (0, 16), White);
            s.field (row, 34, 5, std::string (kRate[m.fcode & 7]) + "KHz", Cyan, -1, Align::Right);
        };
        head (4, "Destin", dest); head (6, "Source1", s1); head (10, "Source2", s2);
        s.text (5, 22, "Remaining", Cyan); s.text (5, 32, timeStr (std::floor (freeSec() * 10.0 + 1e-6) / 10.0) + "sec", Cyan);
        sampleGraphs (s, 2, 0);
        auto group = [&] (int slot, int d, long from, long toIn, long fade, long tfade, int row0, int level, bool fades)
        {
            const auto& m = mem().samples[(size_t) slot];
            const long end = m.susE, to = toIn >= 0 ? toIn : end, words = std::max (1L, m.blocks * 4608L), n = (long) m.pcm.size();
            s.text (row0, 1, "\x93", Cyan); s.text (row0 + 1, 1, "\x93", Cyan);
            s.text (row0, 2, "From", Yellow); s.text (row0 + 1, 2, "To", Yellow); s.text (row0 + 2, 2, "Level", Yellow);
            s.field (row0, 7, 10, std::to_string (from), White, -1, Align::Right); s.field (row0 + 1, 7, 10, std::to_string (to), White, -1, Align::Right); s.field (row0 + 2, 7, 10, std::to_string (level), White, -1, Align::Right);
            s.text (row0, 17, "[", Yellow); s.text (row0, 21, "]", Yellow); s.text (row0 + 1, 17, "[", Yellow); s.text (row0 + 1, 21, "]", Yellow);
            s.text (row0, 18, from == 0 ? "ST" : "***", Cyan); s.text (row0 + 1, 18, to >= end ? "End" : "***", Cyan);
            if (fades) { s.text (row0, 24, "-Fade", Yellow); s.text (row0 + 1, 24, "-Fade", Yellow); s.field (row0, 34, 5, std::to_string (fade), White, -1, Align::Right); s.field (row0 + 1, 34, 5, std::to_string (tfade), White, -1, Align::Right); }
            const double spc = (double) words / 231.0; auto col = [&] (long pos) { return (int) ((double) pos / spc); };
            const int x0 = 32 + 2 * col (from), x1 = std::max (x0 + 2, 32 + 2 * col (to));
            s.fill (x0, 114 + d, x1 - x0, 3, Cyan);
            if (fade > 0) { const int w = std::max (2, 2 * col (fade)); s.fill (x0, 114 + d, w, 6, Cyan); if (w > 4) s.fill (x0 + 2, 118 + d, w - 4, 1, Black); }      // capture 13.12. 11:45: From-Fade = block with a dark slit (row 118)
            if (tfade > 0) { const int w = std::max (2, 2 * col (tfade)); s.fill (x1 - w, 120 + d, w, 3, Cyan); if (w > 4) s.fill (x1 - w + 2, 121 + d, w - 4, 1, Black); }   // To-Fade = framed block rows 120-122, dark row 121
            s.fill (32, 139 + d, 461, 1, White);
            const double k = 19.0 / 65535.0;                                                                                   // firmware rule (rows = value * height / 65535, height 19 = rows 132-150); capture 13.12. 11:45: sample 1 = +4 / -5 rows
            for (int c = 0; c < 231; ++c)
            {
                const long a0 = (long) ((double) c * spc) + 2; if (a0 >= n) break;
                const long a = std::min (n - 1, a0), b2 = std::min (n, std::max (a + 1, (long) ((double) (c + 1) * spc) + 2));
                int lo = 0, hi = 0; for (long i = a; i < b2; ++i) { lo = std::min<int> (lo, m.pcm[(size_t) i]); hi = std::max<int> (hi, m.pcm[(size_t) i]); }
                const int up = std::min (7, (int) std::floor (hi * k)), dn = std::min (11, (int) std::floor (-lo * k));      // inside the strip (rows 132-150): nothing over the thick yellow line (wave rule, user)
                s.fill (32 + 2 * c, 139 + d - up, 2, up + dn + 1, White);
            }
        };
        if (pageId == "Combine")                                                                                          // photo 89dc47c5: Source1 = To / Level (+ To fade), Source2 = From / Level, the second bar covers the whole window
        {
            const auto& m1 = mem().samples[(size_t) s1]; const auto& m2 = mem().samples[(size_t) s2];
            const long end1 = m1.susE, to1 = inT1 >= 0 ? inT1 : end1;
            s.text (7, 1, "\x93", Cyan); s.text (7, 2, "To", Yellow); s.text (8, 2, "Level", Yellow);
            s.field (7, 7, 10, std::to_string (to1), White, -1, Align::Right); s.field (8, 7, 10, std::to_string (inLv1), White, -1, Align::Right);
            s.text (7, 17, "[", Yellow); s.text (7, 21, "]", Yellow); s.text (7, 18, to1 >= end1 ? "End" : "***", Cyan);
            s.text (7, 24, "-Fade", Yellow); s.field (7, 34, 5, std::to_string (inFd2), White, -1, Align::Right);
            s.text (11, 1, "\x93", Cyan); s.text (11, 2, "From", Yellow); s.text (12, 2, "Level", Yellow);
            s.field (11, 7, 10, std::to_string (inF2), White, -1, Align::Right); s.field (12, 7, 10, std::to_string (inLv2), White, -1, Align::Right);
            s.text (11, 17, "[", Yellow); s.text (11, 21, "]", Yellow); s.text (11, 18, inF2 == 0 ? "ST" : "***", Cyan);
            auto wave = [&] (const DiskVolume::Smp& m, int d, long upto)
            {
                const long words = std::max (1L, m.blocks * 4608L), n = (long) m.pcm.size(); const double spc = (double) words / 231.0;
                s.fill (32, 139 + d, 461, 1, White);
                for (int c = 0; c < 231; ++c)
                {
                    const long a0 = (long) ((double) c * spc) + 2; if (a0 >= n) break;
                    const long a = std::min (n - 1, a0), b2 = std::min (n, std::max (a + 1, (long) ((double) (c + 1) * spc) + 2));
                    int lo = 0, hi = 0; for (long i = a; i < b2; ++i) { lo = std::min<int> (lo, m.pcm[(size_t) i]); hi = std::max<int> (hi, m.pcm[(size_t) i]); }
                    const double k = 19.0 / 65535.0;                                                                       // firmware rule as above
                    const int up = std::min (7, (int) std::floor (hi * k)), dn = std::min (11, (int) std::floor (-lo * k));    // inside the strip (rows 132-150)
                    s.fill (32 + 2 * c, 139 + d - up, 2, up + dn + 1, White);
                }
                (void) upto;
            };
            const double spc1 = (double) std::max (1L, m1.blocks * 4608L) / 231.0;
            s.fill (32, 114, std::max (2, 2 * (int) ((double) to1 / spc1)), 3, Cyan); s.fill (32, 114, 2, 6, Cyan);
            s.fill (32, 154, 461, 3, Cyan); s.fill (32, 154, 2, 6, Cyan);
            wave (m1, 0, to1); wave (m2, 40, 0);
            s.text (14, 32, "[", Cyan); s.text (14, 34, "---", Cyan); s.text (14, 38, "]", Cyan);
            s.text (16, 32, "[", Yellow); s.text (16, 38, "]", Yellow); s.text (16, opNorm ? 33 : 34, opNorm ? "Norml" : "Fast", White);
            s.frame (506, 173, 124, 14, Cyan); s.text (22, 32, "W.Graph", Cyan);
            return;
        }
        group (s1, 0, inF1, inT1, inFd1, inFd2, 7, inLv1, true);
        group (s2, 40, inF2, inT2, inFd3, inFd4, 11, inLv2, pageId == "Mixing");
        if (pageId == "Mixing") { s.text (13, 24, "delay", Yellow); s.field (13, 34, 5, std::to_string (inDelay), White, -1, Align::Right); }                 // photo 8b9ec49d: Source2 also has -Fade rows and a delay
        s.text (14, 32, "[", Cyan); s.text (14, 34, "---", Cyan); s.text (14, 38, "]", Cyan);
        s.text (16, 32, "[", Yellow); s.text (16, 38, "]", Yellow); s.text (16, opNorm ? 33 : 34, opNorm ? "Norml" : "Fast", White);
        s.frame (506, 173, 124, 14, Cyan); s.text (22, 32, "W.Graph", Cyan);
        return;
    }
    if ((pageId == "Combine" || pageId == "Mixing" || pageId == "Insert") && ! tsSearch)
    {
        // header: Destin / Source1 / Source2 lines
        auto line = [&] (int row, const char* lb)
        {
            s.text (row, 0, "\004", Cyan); s.text (row, 1, lb, Yellow);
            s.text (row, 9, "[  1]", White); s.text (row, 14, "-", White); s.text (row, 17, ":", White);
            s.field (row, 27, 3, "1", White, -1, Align::Right); s.text (row, 32, "---", Cyan); s.text (row, 36, "KHz", Cyan);
        };
        line (4, "Destin"); line (6, "Source1"); line (10, "Source2");
        s.text (5, 22, "Remaining", Cyan); s.text (5, 32, rem, Cyan);
        const bool mx = pageId == "Mixing", ins = pageId == "Insert", cmb = pageId == "Combine";
        auto pt = [&] (int row, bool br, bool fade)
        {
            s.text (row, 1, "\x93", Cyan); s.text (row, 16, "-", White);
            if (br) s.text (row, 18, "---", Cyan);
            if (fade) s.text (row, 38, "-", White);
        };
        if (cmb) { pt (7, true, true); s.text (8, 16, "-", White); pt (11, true, false); s.text (12, 16, "-", White); }
        else
        {
            pt (7, true, true); pt (8, true, true); s.text (9, 16, "-", White);
            pt (11, true, mx); pt (12, true, mx); s.text (13, 16, "-", White);
            if (mx) s.text (13, 38, "-", White);
        }
        sampleGraphs (s, 2, 0);
        panel (false);
        return;
    }
    if (pageId == "AutoTrunNorm")
    {
        if (atnSt > 0)                                                                                                      // photo b719c6ae: "!!Complete" (yellow, message line) after Exec; "Now Working" before it (OS message table 0xb9213; look = Disk Save)
        {
            if (atnSt == 2) s.textPx (26, 16, "!!", Yellow, 8); else for (int xo : { 2, 10 }) { s.fill (2 * kCellW + xo, 2 * kCellH, 2, 5, Yellow); s.fill (2 * kCellW + xo, 2 * kCellH + 6, 2, 1, Yellow); }
            s.text (2, 3, atnSt == 2 ? "Complete" : "Now Working", Yellow);
        }
        static const char* kAtnMode[3] = { "Truncate-Normalize", "Truncate", "Normalize" };                                  // OS table 0xc07cb
        const bool hov = atnOnMode (mx, my), hovF = atnOnFade (mx, my);                                                     // photo 5e0dfbce: pointer over Mode -> grey bar (cols 1-24), label + value blue
        if (hov) s.cellFill (4, 1, 24, 1, White);
        s.text (4, 6, kAtnMode[atnMode], hov ? Blue : White);
        if (hovF) s.cellFill (4, 37, 3, 1, White);                                                                          // GUESS: Fade value inverse on hover
        s.text (4, 37, atnFade ? "On" : "Off", hovF ? Blue : White);
        if (hov) s.text (4, 1, "Mode", Blue);
        s.text (5, 22, "Remaining", Cyan); s.text (5, 32, partOk() ? timeStr (std::floor (freeSec() * 10.0 + 1e-6) / 10.0) + "sec" : rem, Cyan);
        for (int i = 0; i < 16; ++i)
        {
            const int r = 7 + i, k = atnTop + i; const std::string n = std::to_string (k + 1);
            s.field (r, 5, 3, n, White, -1, Align::Right); s.text (r, 8, ":", White);
            if (slotFilled (k))
            {
                const auto& sm = mem().samples[(size_t) k];
                if (atnMarks[(size_t) k]) s.text (r, 9, "\x90", White);                                                       // ROM Hi 0x90 = check mark (byte-identical to the photo)
                const bool rh = atnOnRow (mx, my) && my / kCellH == r;                                                         // photo 65ed3f0f: pointer on a row -> grey bar over the name (cols 10-25), name blue
                if (rh) s.cellFill (r, 10, 16, 1, White);
                s.text (r, 10, sm.name.substr (0, 16), rh ? Blue : White);
                std::string t = std::to_string (sm.blocks / 10) + "." + std::to_string (sm.blocks % 10);                                    // time = memory blocks / 10 (fits all 28 photo values; the exact length would give .5 for sample 24, photo .4)
                if (t[0] == '0') t.erase (0, 1);                                                                                // ".3" without leading zero (photo)
                s.field (r, 28, 4, t, White, -1, Align::Right); s.text (r, 32, "s", White);
            }
            else { s.text (r, 10, "-", White); s.text (r, 13, ":", White); s.field (r, 23, 3, n, White, -1, Align::Right); dash (r, 28, 3); s.text (r, 32, "s", White); }       // empty slot (photo 03799cfe, 35-38)
        }
        { int c0 = 0, nn = 0; long st = 1; if (atnNumGroup (mx, my, c0, nn, st)) { const std::string n = po (std::to_string (atnTop + my / kCellH - 7 + 1)); s.field (my / kCellH, c0, nn, n.substr (n.size() - (size_t) (8 - c0), (size_t) nn), Blue, White, Align::Right); } }
        return;
    }
    if (((tsLike() && tsSearch) || (pageId == "BitConvert" && bcSearch) || ((pageId == "Truncate" || pageId == "AreaErase") && trSearch) || (pageId == "CutSplice" && csSearch)) && loopSample() >= 0)                                                          // Search screen (photo 36ee1fb6): wide graphs, [From To] line, Zoom X/Y/L
    {
        const auto& sm = mem().samples[(size_t) loopSample()];
        const bool tsv = tsLike() && tsSearch;                                                                              // W.Graph of every wave page = the Time Stretch view (Rule 5)
        const bool tr = ! tsv && (pageId == "Truncate" || pageId == "AreaErase"), cs = ! tsv && pageId == "CutSplice", bc = ! tsv && (pageId == "BitConvert" || tr || cs);                                                                              // Bit Convert uses the same Search screen (photo 4b4f3917)
        const long fFrom = cs ? csFrom : tr ? trFrom : bc ? bcFrom : wF(), fCur = bc ? -1 : tsCur; const int fSel = cs ? csSel : tr ? trSel : bc ? bcSel : wS(), fZy = bc ? 0 : tsZoomY; const bool fZoomOn = bc ? false : tsZoomOn;
        const int slot = loopSample(), n1 = slot + 1;
        s.cellFill (5, 0, 40, 18, Blue);                                                                                    // the parameter page below is replaced completely
        { const bool hn = onSampName (mx, my) && mx < 22 * kCellW; if (hn) s.cellFill (4, 1, 21, 1, White);                       // sample line: lit bar like on the Param page (user 14.12.: no mouse over in the W.Graph)
          s.text (4, 0, "\004", Cyan); s.text (4, 1, std::string ("[") + (n1 < 10 ? "  " : n1 < 100 ? " " : "") + std::to_string (n1) + "]", hn ? Blue : White); s.text (4, 6, sm.name.substr (0, 16), hn ? Blue : White); }
        s.text (5, 32, "[", Cyan); s.text (5, 34, "---", Cyan); s.text (5, 38, "]", Cyan);
        const int R = 582;                                                                                                  // frames run from x 30 to 611
        const WGeoW G = wgw(); const bool inW = pageId == "Insert" || pageId == "Mixing" || pageId == "Combine";
        if (inW) { s.text (4, 25, "Target", Yellow); const bool ht = overlay == Overlay::None && ! ascii && my / kCellH == 4 && mx / kCellW >= 32 && mx / kCellW < 39; if (ht) s.cellFill (4, 32, 7, 1, White); s.text (4, 32, inTarget == 0 ? "Source1" : "Source2", ht ? Blue : White); }   // capture 11:40: "Target" yellow, "Source1" white (hover / switching GUESS)
        s.fill (30, 49, R, 54, Black);
        for (int y : { 49, G.ov1 - 1, G.pb0, 102 }) s.fill (30, y, R, 1, Yellow);
        s.fill (30, G.ov1, R, G.pb0 - G.ov1, Blue);                                                                        // blue rows between the overview and the strip box (captures Mixing 11:40, Bit Convert 13:55; user 14.12.: no black bar)
        s.fill (30, G.thick, R, 2, Yellow);
        s.fill (30, 49, 2, G.ov1 - 49, Yellow); s.fill (609, 49, 2, G.ov1 - 49, Yellow); s.fill (30, G.pb0, 2, 103 - G.pb0, Yellow); s.fill (609, G.pb0, 2, 103 - G.pb0, Yellow);
        s.fill (11, G.lb0, 14, 1, Yellow); s.fill (10, G.lb0, 2, 103 - G.lb0, Yellow); s.fill (23, G.lb0, 2, 103 - G.lb0, Yellow); s.fill (10, 102, 15, 1, Yellow); s.fill (12, G.lb0 + 1, 11, 101 - G.lb0, Black);       // zoom box
        const long words = std::max (1L, sm.blocks * 4608L), n = (long) sm.pcm.size();
        const double spc = (double) words / 294.1;                                                                          // words per screen pixel (photos: 13824 -> 47, 9216 -> 31)
        const long to = cs ? (csTo >= 0 ? csTo : sm.susE) : tr ? (trTo >= 0 ? trTo : sm.susE) : bc ? (bcTo >= 0 ? bcTo : sm.susE) : (wT() >= 0 ? wT() : sm.susE);
        auto col = [&] (long pos) { return (int) ((double) pos / spc); };
        const bool cur = fZoomOn && fCur >= 0 && fCur < n;
        { const int l = std::max (32, 32 + 2 * col (fFrom)), r = std::min (609, std::max (l + 2, 32 + 2 * col (to))); s.fill (l, inW ? 50 : 51, r - l, 3, Cyan); }      // bar From .. To (photos: 1753..11954 = x 106..540, 4381..6750 = x 312..462; Mixing capture: rows 50-52)
        if (inW)                                                                                                            // capture 11:46: From-Fade rows 53-55 (dark row 54), To-Fade rows 56-58 (dark row 57), as on the Param page
        {
            const long fa = inTarget == 0 ? inFd1 : inFd3, fb = inTarget == 0 ? inFd2 : inFd4; const int x0 = std::max (32, 32 + 2 * col (fFrom)), x1 = std::min (609, std::max (x0 + 2, 32 + 2 * col (to)));
            if (fa > 0) { const int w = std::max (2, std::min (x1 - x0, 2 * col (fa))); s.fill (x0, 53, w, 3, Cyan); if (w > 4) s.fill (x0 + 2, 54, w - 4, 1, Black); }
            if (fb > 0) { const int w = std::max (2, std::min (x1 - x0, 2 * col (fb))); s.fill (x1 - w, 56, w, 3, Cyan); if (w > 4) s.fill (x1 - w + 2, 57, w - 4, 1, Black); }
        }
        s.fill (32, G.cen, 577, 1, White);                                                                                  // centre line over the whole box (photo 8e3aa137)
        const bool tsW = ! bc, wDrag = tsW && tsDrag && tsDb > tsDa, wArea = tsW && ! tsDrag && tsHas;                      // Time Stretch W.Graph (capture 12.12. 13:14): the marked area of the Param page is shown (cyan, blue wave), red wave while dragging
        long dw0 = 0, dws = 1; if (tsW) tsDetWin (dw0, dws); else { dws = fZy == 0 ? 1 : 11; dw0 = fCur - (fZy == 0 ? 67L : 53L) * dws; }
        int hx0 = 32 + 2 * col (std::max (0L, dw0)), hw = std::max (2, 2 * ((int) std::round (271.0 * (double) dws / spc)));      // the cyan window = what the detail shows (Zoom X)
        if (wDrag) { hx0 = 32 + 2 * col (tsDa); hw = std::max (2, 2 * (col (tsDb) - col (tsDa))); } else if (wArea) { hx0 = 32 + 2 * col (tsAa); hw = std::max (2, 2 * (col (tsAb) - col (tsAa))); }
        const bool hlOn = wDrag || wArea || (cur && ! (tsW && tsDrag));
        { const int l = std::max (32, hx0), r = std::min (609, hx0 + hw); if (hlOn && r > l) s.fill (l, G.in0, r - l, G.in1 - G.in0, Cyan); }    // detail window / marked area, inside the yellow frame (x 32-608, y 64-101)
        if (n > 0)
            for (int c = 0; c < 288; ++c)
            {
                const long a0 = (long) ((double) c * spc) + 2; if (a0 >= n) break;
                const long a = std::min (n - 1, a0), b = std::min (n, std::max (a + 1, (long) ((double) (c + 1) * spc) + 2));
                int lo = 0, hi = 0; for (long i = a; i < b; ++i) { lo = std::min<int> (lo, sm.pcm[(size_t) i]); hi = std::max<int> (hi, sm.pcm[(size_t) i]); }
                const double kw = tsv ? (double) (G.in1 - G.in0) / 65535.0 : (bc ? 17.0 : 32.0) / 32768.0;                       // wave rule (firmware): value * height of the strip / 65535                                              // Insert / Mixing / Combine: firmware rule, height 34 (rows 68-101; capture 11:40: sample 1 = +8 / -10 rows)
                const int up = std::min (G.up, (int) std::floor (hi * kw)), dn = std::min (G.dn, (int) std::floor (-lo * kw));      // clipped inside the strip (wave rule)
                s.fill (32 + 2 * c, G.cen - up, 2, up + dn + 1, hlOn && 32 + 2 * c >= hx0 && 32 + 2 * c < hx0 + hw ? (wDrag ? Red : Blue) : White);
            }
        if (sm.susE < words && n < sm.susE) s.fill (32 + 2 * col (sm.susE), G.in0, 2, G.cen - G.in0 + 1, White);                             // End marker, data stops before "End" (photo 8e3aa137)
        if (tsW && tsTime >= 0) s.fill (32 + 2 * col (tsTime), G.in0, 2, G.in1 - G.in0, Red);                                        // red line (Current Point, click in the detail) like the Param page
        if (tsW && plZone == 14 && (plMode != 0 || plPos > 0)) { const int xa = 32 + 2 * col (plA), xb = 32 + 2 * col ((long) plPos); s.fill (std::min (xa, xb), G.pb0 + 1, std::max (2, std::abs (xb - xa) + 2), 3, plMode == 2 ? Green : Red); s.fill (xb, G.in0, 2, G.in1 - G.in0, Red); }      // play display: bar in the play bar above the strip (red / green) + red line (GUESS 12.12.: rows 59-61 = the black rows of the bar, like the Param page)
        if (fCur >= 0 && ! wArea && ! wDrag && ! inW) s.fill (32 + 2 * col (fCur), G.in0, 2, G.in1 - G.in0, Red);      // (Mixing capture 11:46: no red cursor line in the strip)                           // cursor line (not with a marked area: capture 12.12. 13:14) (without a cursor: x 380 on photo 36ee1fb6 = GUESSED position)
        // [From To]: line (OS skeleton 0xc06ec: "[" col 1, "]:" col 19, "D:" col 30)
        s.text (13, 1, "[", Yellow); s.text (13, 5, "From", fSel == 0 ? Red : Cyan); s.text (13, 13, "To", fSel == 1 ? Red : Cyan);
        if (! bc) { const int hp = tsPointAt (mx, my); if (hp == 0) { s.cellFill (13, 5, 4, 1, fSel == 0 ? Red : Cyan); s.text (13, 5, "From", Blue); } else if (hp == 1) { s.cellFill (13, 12, 4, 1, fSel == 1 ? Red : Cyan); s.text (13, 13, "To", Blue); } }      // hover (captures 12.12. 14:03 / 14:04): bar in the colour of the label (red = selected, cyan), text blue; From cols 5-8, To cols 12-15
        s.text (13, 19, "]:", Yellow); s.text (13, 30, "D:", Yellow);
        const int wgf = tsv ? wgFieldAt (mx, my) : 0;                                                                       // user 14.12.: the white values of ":" and "D:" can be changed (lit while the mouse is on them)
        s.field (13, 22, 7, std::to_string (fSel == 0 ? fFrom : to), wgf == 1 ? Blue : White, wgf == 1 ? (int) White : -1, Align::Right);
        s.field (13, 32, 6, std::to_string (bc || pageId != "TimeStretch" ? (long) (((fSel == 0 ? fFrom : to) >= 0 && (fSel == 0 ? fFrom : to) < (long) sm.pcm.size()) ? sm.pcm[(size_t) (fSel == 0 ? fFrom : to)] : 0) : fFrom - to), wgf == 2 ? Blue : White, wgf == 2 ? (int) White : -1, Align::Right);                                          // D: Bit / Truncate / Cut: sample value at the selected point (photos: pcm[0] = -1625 of sample 6, 0 after the fade-in of Truncate); Time Stretch: From - To (GUESS, does not fit all photos)
        // detail: wide
        s.fill (11, 118, 14, 1, Yellow); s.fill (10, 118, 2, 65, Yellow); s.fill (23, 119, 2, 64, Yellow); s.fill (10, 182, 15, 1, Yellow); s.fill (12, 119, 11, 63, Black);
        s.fill (30, 118, R, 1, Yellow); s.fill (30, 182, R, 1, Yellow); s.fill (30, 119, 2, 64, Yellow); s.fill (609, 119, 2, 64, Yellow); s.fill (32, 119, R - 4, 63, Black);
        s.fill (46, 113, 545, 5, Black); s.fill (46, 113, 545, 1, Yellow); s.fill (46, 117, 545, 1, Yellow); s.fill (46, 113, 2, 5, Yellow); s.fill (590, 113, 2, 5, Yellow);      // row 112 stays blue (user 14.12.); user 14.12. 09:02: the side lines of box 4 were lost by a comment
        s.fill (44, 119, 3, 63, Yellow); s.fill (594, 119, 4, 63, Yellow); s.fill (590, 119, 2, 63, Yellow);       // right of the detail like the Loop W.Graph (thin line 590-591, bar 594-597); before 592-593 / 596-597 by rounding (user 12.12.: same as Loop)
        if (cur)
        {
            if (tsW && tsHas) { long w0 = 0, wst = 1; tsDetWin (w0, wst); tsDetailPlot (s, sm.pcm, w0, 48, 590, 149, 31, fZy, sm.susE, (int) wst, opNorm, tsLvPos()); }      // marked area: the detail shows exactly the area, no cursor line (capture 12.12. 13:14)
            else if (tsW) { long w0 = 0, wst = 1; tsDetWin (w0, wst); tsDetailPlot (s, sm.pcm, w0, 48, 590, 149, 31, fZy, sm.susE, (int) wst, opNorm, tsLvPos()); s.fill (48 + 2 * (int) ((fCur - w0) / std::max (1L, wst)), 119, 2, 63, Red); }
            else { const int off = fZy == 0 ? 67 : 53, st = fZy == 0 ? 1 : 11; tsDetailPlot (s, sm.pcm, fCur - (long) off * st, 48, 590, 149, 31, fZy, sm.susE, 0, true, -1); s.fill (48 + 2 * off, 119, 2, 63, Red); }
            if (tsW) { long w0 = 0, wst = 1; tsDetWin (w0, wst); const long wl = 271L * wst;
                       { const long sp = fSel == 0 ? fFrom : to; if (sp >= w0 && sp < w0 + wl) s.fill (48 + 2 * (int) ((sp - w0) / wst), 119, 2, 63, Green); }      // the point selected for editing = green line in graphic C (manual OP-760-1 p.4-7 / 4-9)
                       if (tsTime >= w0 && tsTime < w0 + wl) s.fill (48 + 2 * (int) ((tsTime - w0) / wst), 119, 2, 63, Red);
                       if (plZone == 14 && (long) plPos >= w0 && (long) plPos < w0 + wl) { const int xp = 48 + 2 * (int) (((long) plPos - w0) / wst); s.fill (48, 114, std::max (2, xp - 48), 3, Green); s.fill (xp, 119, 2, 63, Red); } }      // red line / green play bar above the detail                                                                                  // cursor in the detail
            if (! tsW) { s.fill (46, 118, 546, 1, Magenta); s.fill (46, 182, 546, 1, Magenta); s.fill (46, 119, 2, 63, Magenta); s.fill (590, 119, 2, 63, Magenta); }   // photo 8e3aa137: frame of the curve is violet
        }
        if (tsW && overlay == Overlay::None && ! ascii && ! selSample)                                                // Time Stretch W.Graph: violet frame only around the yellow box under the mouse (like the Loop page, user 12.12.)
        {
            struct Z { int x, y, w, h; };
            const Z zw[9] = { { 30, G.ov0, 581, G.ov1 - G.ov0 }, { 30, G.pb0, 581, G.pb1 - G.pb0 }, { 30, G.st0, 581, G.st1 - G.st0 }, { 10, G.lb0, 15, G.lb1 - G.lb0 }, { 46, 113, 546, 5 }, { 46, 118, 546, 65 }, { 10, 118, 15, 65 }, { 30, 118, 15, 65 }, { 596, 118, 15, 65 } };      // user 14.12. 09:02: left line of the right box on the outer half of the bar (596-597), right line on the frame (609-610), like the left box
            for (const auto& q : zw) if (mx >= q.x && mx < q.x + q.w && my >= q.y && my < q.y + q.h)
            { s.fill (q.x, q.y, q.w, 1, Magenta); s.fill (q.x, q.y + q.h - 1, q.w, 1, Magenta); s.fill (q.x, q.y, 2, q.h, Magenta); s.fill (q.x + q.w - 2, q.y, 2, q.h, Magenta); break; }
        }
        if (tsW && plZone == 14) { s.fill (32 * kCellW, 5 * kCellH, 7 * kCellW, kCellH, Blue); s.text (5, 32, "[", Cyan); s.field (5, 34, 4, std::to_string (plPct) + "%", Cyan, -1, Align::Right); s.text (5, 38, "]", Cyan); }       // play: "[ nn%]" like the Param page
        s.text (23, 9, "Zoom", Yellow); s.text (23, 14, "X:", Yellow); s.text (23, 20, "Y:", Yellow); s.text (23, 26, "L:", Yellow); if (! bc && cur && ! opNorm) { const bool hl = tsLAt (mx, my); s.field (23, 28, 3, tsMoveL ? "On" : "Off", hl ? Blue : White, hl ? (int) White : -1, Align::Left); }      // Fast: L On / Off (captures 13:29 / 13:33: white, hover white field + blue text)
        else s.text (23, 28, "---", cur ? White : Cyan);       // Norm1: L:--- white (zoom shown, capture 13:14)
        if (cur) { if (tsXAt (mx, my)) { s.cellFill (23, 16, 3, 1, White); tsZoomIcons (s, 258, 185, Blue); } else tsZoomIcons (s, 258, 185); { const bool hy = tsYAt (mx, my); s.field (23, 22, 3, fZy == 0 ? "Max" : std::to_string (fZy), hy ? Blue : White, hy ? (int) White : -1, fZy == 0 ? Align::Left : Align::Right); } } else { s.text (23, 16, "---", Cyan); s.text (23, 22, "---", Cyan); }
        { const bool hf = ! bc && overlay == Overlay::None && ! ascii && ! selSample && my / kCellH == 23 && mx / kCellW >= 32 && mx / kCellW < 39;      // capture 12.12. 13:29: "[ Fast]" / "[Norm1]", brackets cyan, text white; hover like the Param page (white field, blue text)
          s.text (23, 32, "[", Cyan); s.text (23, 38, "]", Cyan); if (hf) s.fill (33 * kCellW, 23 * kCellH, 5 * kCellW, kCellH, White);
          const bool nrm = bc ? true : opNorm; s.text (23, nrm ? 33 : 34, nrm ? "Norml" : "Fast", hf ? Blue : White); }
        return;
    }
    drawSampHead (s);
    if (pageId == "CutSplice" && loopSample() >= 0)
    {
        const auto& sm = mem().samples[(size_t) loopSample()];
        const long words = std::max (1L, sm.blocks * 4608L), n = (long) sm.pcm.size(), end = sm.susE, to = csTo >= 0 ? csTo : end;
        s.text (7, 3, "\x93", csSel == 0 ? Red : Cyan); s.text (8, 3, "\x93", csSel == 1 ? Red : Cyan);
        const long vals[3] = { csFrom, to, csFade };
        for (int i = 0; i < 3; ++i) s.field (7 + i, 18, 10, std::to_string (vals[i]), White, -1, Align::Right);
        { int hr = 0, hc = 0, hn = 0; long hs = 1; if (trGroup (mx, my, hr, hc, hn, hs)) { if (hc == 4) trLabelBar (s, hr); else { const std::string v = std::to_string (vals[hr - 7]); s.field (hr, hc, hn, po (v).substr (po (v).size() - (size_t) (28 - hc), (size_t) hn), Blue, White, Align::Right); } } }
        for (int r : { 7, 8 })
        {
            const bool st = r == 7 ? csFrom == 0 : to >= end;
            s.text (r, 29, "[", Yellow); s.text (r, 35, "]", Yellow);
            if (! st) s.text (r, 31, "***", Cyan);
            else if (r == 7) s.text (r, 30, sm.susS == 0 ? "ST&LP" : "Start", Cyan); else s.text (r, 31, "End", Cyan);   // From at 0: ST&LP when the loop starts there too (photo 936805fc; rule GUESSED)
        }
        double mxa = 1; for (auto v : sm.pcm) mxa = std::max (mxa, (double) std::abs ((int) v));
        drawTsWave (s, &sm, 11.0 / mxa);                                                                                  // wave area like Time Stretch / Loop (Rule 5); strip auto scaled (photos 6aefa461 / 936805fc)
        if (csFade > 0)                                                                                                    // overview: Fade = blocks at both ends of From..To like the Truncate fades (rows 114-119 / 120-122 with dark slits; GUESS for Cut & Splice)
        {
            const double spc = (double) words / wg().cols; auto px = [&] (long pos) { return std::min (491, 32 + 2 * (int) ((double) pos / spc)); };
            const int x0 = px (csFrom), x1 = std::max (x0 + 2, px (to)), w = std::max (2, std::min (x1 - x0, px (csFrom + csFade) - x0));
            s.fill (x0, 114, w, 6, Cyan); if (w > 4) s.fill (x0 + 2, 118, w - 4, 1, Black);
            s.fill (x1 - w, 120, w, 3, Cyan); if (w > 4) s.fill (x1 - w + 2, 121, w - 4, 1, Black);
        }
        (void) n;
    }
    else if (pageId == "AreaErase" || pageId == "CutSplice")
    {
        const bool area = pageId == "AreaErase";
        const int rows = area ? 4 : 3;
        for (int r = 0; r < rows; ++r) s.text (7 + r, 27, "-", White);
        s.text (7, 3, "\x93", Cyan); s.text (area ? 9 : 8, 3, "\x93", Cyan);
        s.text (7, 31, "---", Cyan); s.text (area ? 9 : 8, 31, "---", Cyan);
        sampleGraphs (s, 0, 0); panel (true);
    }
    else if (pageId == "BitConvert")
    {
        const auto* sm = loopSample() >= 0 ? &mem().samples[(size_t) loopSample()] : nullptr;
        if (! sm)
        {
            for (int r : { 7, 8, 10, 11 }) s.text (r, 27, "-", White);
            s.text (7, 3, "\x93", Cyan); s.text (8, 3, "\x93", Cyan);
            s.text (7, 31, "---", Cyan); s.text (8, 31, "---", Cyan);
            sampleGraphs (s, 1, 0); panel (true);
        }
        else
        {
            const long to = bcTo >= 0 ? bcTo : sm->susE;
            s.text (7, 3, "\x93", bcSel == 0 ? Red : Cyan); s.text (8, 3, "\x93", bcSel == 1 ? Red : Cyan);
            s.field (7, 19, 9, std::to_string (bcFrom), White, -1, Align::Right); s.field (8, 19, 9, std::to_string (to), White, -1, Align::Right);
            { int hr = 0, hc = 0, hn = 0; long hs = 1; if (trGroup (mx, my, hr, hc, hn, hs)) { if (hc == 4) trLabelBar (s, hr); else { const std::string v = std::to_string (hr == 7 ? bcFrom : to); s.field (hr, hc, hn, po (v).substr (po (v).size() - (size_t) (28 - hc), (size_t) hn), Blue, White, Align::Right); } } }   // like Truncate (Rule 4)
            s.text (7, 29, "[", Yellow); s.text (7, 35, "]", Yellow); s.text (8, 29, "[", Yellow); s.text (8, 35, "]", Yellow);   // photo: [Start] / [ End ] = the point types of F1 (Set Point)
            if (bcFrom == 0) s.text (7, 30, "Start", Cyan); else s.text (7, 31, "***", Cyan);                            // a free point: "***" (as Truncate / Cut & Splice, Rule 4)
            if (to >= sm->susE) s.text (8, 31, "End", Cyan); else s.text (8, 31, "***", Cyan);
            const int hf = bcField (mx, my);
            const std::string vb = bcBit == 0 ? "Off" : std::to_string (bcBit) + "bit", vs = bcSkip == 0 ? "Off" : std::to_string (bcSkip) + "step";
            if (hf == 3) s.cellFill (10, 4, 24, 1, White); if (hf == 4) s.cellFill (11, 4, 24, 1, White);                 // hover bar GUESSED (as on the other pages)
            s.text (10, 4, "Bit", hf == 3 ? Blue : Yellow); s.text (11, 4, "Skip Address", hf == 4 ? Blue : Yellow);
            s.field (10, 19, 9, vb, hf == 3 ? Blue : White, hf == 3 ? (int) White : -1, Align::Right);
            s.field (11, 19, 9, vs, hf == 4 ? Blue : White, hf == 4 ? (int) White : -1, Align::Right);
            drawTsWave (s, sm, 10.0 / 32768.0);                                                                          // wave area like Time Stretch / Loop (Rule 5); strip scale of photo 4bd2e4eb
            (void) to;
        }
    }
    else if (pageId == "TimeStretch")
    {
        const int q = loopSample();                                                                                          // chosen slot (same as the header)
        const DiskVolume::Smp* sm = q >= 0 ? &mem().samples[(size_t) q] : nullptr;
        static const int kHz[8] = { 48000, 44100, 24000, 22050, 30000, 15000, 32000, 16000 };                                  // Rate: 30 kHz = frequency code 4 (photo f27fb15c: 12259 words = 0.408 s)
        auto tm = [&] (long w) { const int hz = sm ? kHz[sm->fcode & 7] : 48000; char b[16]; std::snprintf (b, sizeof b, "%ld.%03lds", (long) (w / hz), (long) ((long long) (w % hz) * 1000 / hz)); return std::string (b); };
        s.text (7, 1, "\x93", sm && wS() == 0 ? Red : Cyan); s.text (8, 1, "\x93", sm && wS() == 1 ? Red : Cyan);
        if (sm) { const int hp = tsPointAt (mx, my); if (hp == 0) { s.cellFill (7, 2, 4, 1, Yellow); s.text (7, 2, "From", Blue); } else if (hp == 1) { s.cellFill (8, 2, 2, 1, Yellow); s.text (8, 2, "To", Blue); } }      // hover on From / To: bar in the colour of the label (yellow here), text blue (GUESS 12.12. by the rule of the captures 14:03 / 14:04 on the enlarged view)       // capture 15:54: without a sample both arrows are cyan                           // red = the point that is edited (as on the Loop page)
        if (! sm)
        {
            for (int r : { 7, 8, 9 }) s.text (r, 18, "-", White);
            s.text (7, 20, "---", Cyan); s.text (8, 20, "---", Cyan);
            dash (10, 12, 5); s.text (7, 37, "-%", White); s.text (8, 38, "-", White); s.text (9, 38, "-", White);
            s.text (12, 7, "-", White); s.text (13, 7, "-", White); s.text (12, 23, "-", White); s.text (12, 38, "-", White);
            dash (13, 17, 5); dash (13, 32, 5);
        }
        else
        {
            const long from = wF(), to = wT() >= 0 ? wT() : sm->susE, len = std::max (0L, to - from), ns = len * tsRatio / 100;
            const long total = sm->blocks * 4608L - len + ns;                                                                            // photos: 13824 - 10201 + 4692 = 8315 (not rounded to blocks)
            s.field (7, 14, 5, std::to_string (from), White, -1, Align::Right); s.text (7, 20, from == sm->startW ? "ST" : "***", Cyan);
            s.field (8, 14, 5, std::to_string (to), White, -1, Align::Right); s.text (8, 20, to == sm->susE ? "End" : "***", Cyan);
            s.field (9, 14, 5, std::to_string (len), White, -1, Align::Right); s.field (10, 13, 6, tm (len), Cyan, -1, Align::Right);       // colour check 12.12. (capture 12:53): -Time value cyan
            { int hr = 0, hc = 0, hn = 0; long hs = 1; if (tsGroup (mx, my, hr, hc, hn, hs)) { const std::string v = std::to_string (hr == 7 ? from : to); s.field (hr, hc, hn, po (v).substr (po (v).size() - (size_t) (19 - hc), (size_t) hn), Blue, White, Align::Right); } }       // photo: pair under the pointer inverse
            { const int hf = tsField (mx, my);
              if (hf) { s.cellFill (6 + hf, 26, 13, 1, White); s.text (6 + hf, 26, hf == 1 ? "Ratio" : hf == 2 ? "Fade" : "Mode", Blue); }              s.field (7, 35, 4, std::to_string (tsRatio) + "%", hf == 1 ? Blue : White, hf == 1 ? (int) White : -1, Align::Right);
              s.field (8, 37, 2, tsAuto ? "**" : std::to_string (tsFade), hf == 2 ? Blue : White, hf == 2 ? (int) White : -1, Align::Right);
              if (tsAuto) s.text (8, 35, "**", White);                                                                    // photo 2e73d496: Fade ****  (Mode Auto)
              s.field (9, 33, 6, tsAuto ? "Auto" : "Manual", hf == 3 ? Blue : White, hf == 3 ? (int) White : -1, Align::Right); }
            const int cents = (int) std::lround (1200.0 * std::log2 (tsRatio / 100.0)), cor = (int) std::lround (cents / 100.0), fin = cents - cor * 100;    // manual: Coarse/Fine are set so that the pitch stays (46% -> -13/-44, 400% -> 24/0: photos)
            s.field (12, 5, 3, std::to_string (cor), Cyan, -1, Align::Right); s.field (13, 5, 3, std::to_string (fin), Cyan, -1, Align::Right);       // colour check 12.12. (capture 12:53): Cor, Fin, Length, Total and their times are cyan
            s.field (12, 19, 5, std::to_string (ns), Cyan, -1, Align::Right); s.field (13, 18, 6, tm (ns), Cyan, -1, Align::Right);
            s.field (12, 34, 5, std::to_string (total), Cyan, -1, Align::Right); s.field (13, 33, 6, tm (total), Cyan, -1, Align::Right);
        }
        drawTsWave (s, sm, 22.0 / 32768.0);                                                                 // wave area (shared with Truncate, Cut & Splice, Area Erase, Bit Convert: Rule 5)
    }
    else if (pageId == "RateConvert")
    {
        box1 (26, 126, 612, 181); frame1 (26, 126, 612, 181);
        const auto* sm = loopSample() >= 0 ? &mem().samples[(size_t) loopSample()] : nullptr;
        if (sm)
        {
            static const char* kR[8] = { "48", "44.1", "24", "22.05", "30", "15", "32", "16" };
            static const double kHz[8] = { 48, 44.1, 24, 22.05, 30, 15, 32, 16 };
            const int oc = sm->fcode & 7, nc = rcNew < 0 ? oc : rcNew;
            const long nb = std::max (1L, (long) std::ceil ((double) sm->blocks * kHz[nc] / kHz[oc] / std::pow (2.0, (rcCoarse + rcFine / 100.0) / 12.0)));                        // photo: 11 blocks 48 -> 15 kHz = .4sec (ceil of 3.4 blocks)
            auto len = [] (long b) { std::string x = std::to_string (b / 10) + "." + std::to_string (b % 10) + "sec"; return b < 10 ? x.substr (1) : x; };
            const int hf = rcField (mx, my);
            static const char* lb[3] = { "Sampling Rate", "Coarse", "Fine" };
            for (int i = 0; i < 3; ++i)
            {
                const bool h = hf == i + 1;
                if (h) s.cellFill (7 + i, 2, 38, 1, White);
                s.text (7 + i, 2, lb[i], h ? Blue : Yellow);
                s.text (7 + i, 28, "\x93", h ? Blue : Yellow);
            }
            s.text (11, 2, "Length", Yellow); s.text (11, 28, "\x93", Yellow);
            s.field (7, 20, 6, std::string (kR[oc]) + "KHz", hf == 1 ? Blue : Cyan, -1, Align::Right);                     // capture 13.12. 13:51: source values cyan
            if (rcDetNote >= 0 && rcDetSmp == loopSample())                                                                   // after F1 Correct: detected key and cents (manual: e.g. [C_4],[-10])
            { s.cellFill (8, 21, 5, 1, hf == 2 ? White : Blue); s.cellFill (9, 21, 5, 1, hf == 3 ? White : Blue);     // OS page text "[***]" lies underneath: clear it
              s.text (8, 21, "[" + noteName (rcDetNote) + "]", hf == 2 ? Blue : Cyan); s.text (9, 21, "[", hf == 3 ? Blue : Cyan); s.field (9, 22, 3, std::to_string (rcDetCent), hf == 3 ? Blue : Cyan, -1, Align::Right); s.text (9, 25, "]", hf == 3 ? Blue : Cyan); }
            else { s.text (8, 21, "[***]", hf == 2 ? Blue : Cyan); s.text (9, 21, "[***]", hf == 3 ? Blue : Cyan); }        // before Correct (pitch unknown); cyan (capture), blue on the lit bar
            s.field (7, 33, 6, std::string (kR[nc]) + "KHz", hf == 1 ? Blue : White, hf == 1 ? (int) White : -1, Align::Right);
            s.field (8, 33, 6, std::to_string (rcCoarse), hf == 2 ? Blue : White, hf == 2 ? (int) White : -1, Align::Right);
            s.field (9, 33, 6, std::to_string (rcFine), hf == 3 ? Blue : White, hf == 3 ? (int) White : -1, Align::Right);
            s.field (11, 19, 7, len (sm->blocks), Cyan, -1, Align::Right); s.field (11, 33, 6, len (nb), Cyan, -1, Align::Right);      // capture 13:51: both lengths cyan
            const long words = std::max (1L, sm->blocks * 4608L), n = (long) sm->pcm.size();
            const double spc = (double) words / 294.1;
            for (int c = 0; c < 291; ++c)
            {
                const long a0 = (long) ((double) c * spc) + 2; if (a0 >= n) break;
                const long a = std::min (n - 1, a0), b2 = std::min (n, std::max (a + 1, (long) ((double) (c + 1) * spc) + 2));
                int lo = 0, hi = 0; for (long i = a; i < b2; ++i) { lo = std::min<int> (lo, sm->pcm[(size_t) i]); hi = std::max<int> (hi, sm->pcm[(size_t) i]); }
                const int up = std::min (26, (int) std::floor (hi * 54.0 / 65535.0)), dn = std::min (27, (int) std::floor (-lo * 54.0 / 65535.0));     // wave rule (firmware): value * 54 rows (127-180) / 65535; capture 13:51: sample 1 = rows 140-169
                s.fill (28 + 2 * c, 153 - up, 2, up + dn + 1, White);
            }
            { const int ex = 28 + 2 * (int) std::min (291.0, (double) n / spc); if (ex < 610) s.fill (ex, 153, 610 - ex, 1, White); }    // photo: level line after the end of the data
        }
        else
        {
            for (int r : { 7, 8, 9, 11 }) s.text (r, 28, "\x93", Yellow);
            dash (7, 19, 3, Cyan); s.text (7, 23, "KHz", Cyan); dash (7, 32, 3, White); s.text (7, 36, "KHz", White);          // OS record 0xa1e56: KHz (col 23) cyan, KHz (col 36) white, sec cyan; dashes in the colour of their unit (GUESS)
            s.text (8, 38, "-", White); s.text (9, 38, "-", White);
            dash (11, 18, 4, Cyan); s.text (11, 23, "sec", Cyan); dash (11, 31, 4, Cyan); s.text (11, 36, "sec", Cyan);
        }
    }
    else if (pageId == "CompExpand")
    {
        box1 (26, 126, 612, 181); frame1 (26, 126, 612, 181); frame1 (34, 129, 498, 178); frame1 (506, 129, 604, 178);
        const auto* sm = loopSample() >= 0 ? &mem().samples[(size_t) loopSample()] : nullptr;
        if (sm)
        {
            static const char* lb[6] = { "Threshold", "Ratio", "Level", "Attack", "Release", "Normalize" };
            const std::string v[6] = { std::to_string (ceThr) + "%", std::to_string (ceRatio) + "%", std::to_string (ceLevel) + "%", std::to_string (ceAtk), std::to_string (ceRel), ceNorm ? "On" : "Off" };
            const int hf = ceField (mx, my);
            for (int i = 0; i < 6; ++i)
            {
                const bool h = hf == i + 1;
                if (h) s.cellFill (7 + i, 4, 32, 1, White);                                                                // photo c2a3cef9: bar over label and value
                s.text (7 + i, 4, lb[i], h ? Blue : Yellow);
                s.field (7 + i, 27, 9, v[(size_t) i], h ? Blue : White, h ? (int) White : -1, Align::Right);
            }
            // input level (absolute value) from the bottom of the left box, 232 columns over the sample memory
            const long words = std::max (1L, sm->blocks * 4608L), n = (long) sm->pcm.size();
            const double spc = (double) words / 234.5;
            int prevH = -1;                                                                                                 // polyline of the column maxima (photo: thin comb, not filled down to the baseline)
            for (int c = 0; c < 232; ++c)
            {
                const long a0 = (long) ((double) c * spc) + 2; if (a0 >= n) break;
                const long a = std::min (n - 1, a0), b2 = std::min (n, std::max (a + 1, (long) ((double) (c + 1) * spc) + 2));
                int mxv = 0; for (long i = a; i < b2; ++i) mxv = std::max (mxv, std::abs ((int) sm->pcm[(size_t) i]));
                const int hgt = std::min (47, (int) std::floor (mxv * 48.0 / 32768.0));                                     // capture 13.12. 13:52: sample 1 peaks at row 149 (28 rows over the baseline 177) = |value| * 48 rows / 32768
                const int lo = prevH < 0 ? hgt : std::min (prevH, hgt), hi = prevH < 0 ? hgt : std::max (prevH, hgt);
                s.fill (36 + 2 * c, 177 - hi, 2, hi - lo + 1, White); prevH = hgt;
            }
            s.fill (36, 177, 462, 1, White);                                                                                 // photo: flat baseline across the whole box
            // transfer graph: slope 1 up to the threshold, then slope Ratio; clipped at the top (photo: 48% / 168% -> corner at x 555, top reached at x 585)
            const int gx0 = 508, gy0 = 177, gw = 96, gh = 48;
            const double T = ceThr / 100.0, R = ceRatio / 100.0;
            auto yOf = [&] (double x) { double y = x <= T ? x : T + (x - T) * R; return std::min (1.0, std::max (0.0, y)); };
            const Col lineCol = ceDrag ? Red : Green;
            for (int gx = 0; gx < gw; gx += 2)                                                                              // thin line, 1 row where it is flat, spans where it is steep
            {
                const int ya = gy0 - (int) std::lround (yOf ((double) gx / gw) * (gh - 1)), yb = gy0 - (int) std::lround (yOf ((double) (gx + 2) / gw) * (gh - 1));
                const int lo = std::min (ya, yb), hi = std::max (ya, yb);
                s.fill (gx0 + gx, lo, 2, std::max (1, hi - lo), lineCol);
            }
            s.fill (gx0 + gw - 2, gy0 - (int) std::lround (yOf (1.0) * (gh - 1)), 2, 1, lineCol);
            { int n1, m1, n2, m2; ceNodes (ceThr, ceRatio, n1, m1, n2, m2); if (n2 >= gx0 + gw - 1 && m2 > gy0 - (gh - 1)) s.fill (gx0 + gw, gy0 - (gh - 1), 2, m2 - (gy0 - (gh - 1)), lineCol); }   // photo: slope 0 -> vertical line up the right edge
            const int ax = gx0 + (int) std::lround (T * gw), ay = gy0 - (int) std::lround (yOf (T) * (gh - 1));
            const Col nodeCol = ceDrag ? Red : Cyan;                                                                        // capture 13:52: the two handles are cyan squares on the green line
            s.fill (ax - 2, ay - 1, 6, 3, nodeCol);
            { int n1, m1, n2, m2; ceNodes (ceThr, ceRatio, n1, m1, n2, m2); s.fill (std::min (n2 - 2, gx0 + gw - 2), m2 - 1, 6, 3, nodeCol); }
        }
        else { for (int r = 7; r <= 11; ++r) s.text (r, 35, "-", White); dash (12, 33, 3); }
    }
    else if (pageId == "DigitalFilter")
    {
        box1 (26, 126, 612, 181); frame1 (26, 126, 612, 181);
        const auto* sm = loopSample() >= 0 ? &mem().samples[(size_t) loopSample()] : nullptr;
        if (sm)
        {
            static const char* kMode[4] = { "LPF", "HPF", "+Emphasis", "-Emphasis" };                                           // manual p.3-52
            const std::string v[4] = { kMode[dfMode], dfCut == 0 ? std::string ("D.C cut") : std::to_string (dfCut / 10) + "." + std::to_string (dfCut % 10), std::to_string (dfRes), std::to_string (dfLevel) };
            static const char* lb[4] = { "Filter Mode", "CutOff Freq", "Resonance", "Level" };
            const int hf = dfField (mx, my);
            if (dfSt == 2 || dfSt == 3)                                                                                     // photos 800c33b2, b53454ab: "!!Now Working  .n" (n = tenths of seconds done)
            {
                if (dfSt == 3) s.textPx (26, 16, "!!", Yellow, 8); else for (int xo : { 2, 10 }) { s.fill (2 * kCellW + xo, 2 * kCellH, 2, 5, Yellow); s.fill (2 * kCellW + xo, 2 * kCellH + 6, 2, 1, Yellow); }
                s.text (2, 3, dfSt == 3 ? "Complete" : "Now Working", Yellow);
                if (dfSt == 2) { s.text (2, 19, ".", Cyan); s.text (2, 20, std::to_string ((int) (sm->blocks * std::min (1.0, dfMs / 1200.0))), Cyan); }
            }
            for (int i = 0; i < 4; ++i)
            {
                const bool h = hf == i + 1;
                if (h) s.cellFill (7 + i, 4, 32, 1, White);                                                                // photo 5a9b3a88: bar over label and value
                s.text (7 + i, 4, lb[i], h ? Blue : Yellow);
                if (dfMode >= 2 && (i == 1 || i == 2)) { if (i == 1) dash (8, 30, 5); else s.text (9, 35, "-", White); }                // photo 02c12712: +/-Emphasis ignore CutOff and Resonance
                else s.field (7 + i, 27, 9, v[(size_t) i], h ? Blue : White, h ? (int) White : -1, Align::Right);
            }
            const long words = std::max (1L, sm->blocks * 4608L), n = (long) sm->pcm.size();
            const double spc = (double) words / 294.1;
            s.fill (28, 153, 583, 1, White);                                                                                // centre line
            for (int c = 0; c < 291; ++c)
            {
                const long a0 = (long) ((double) c * spc) + 2; if (a0 >= n) break;
                const long a = std::min (n - 1, a0), b = std::min (n, std::max (a + 1, (long) ((double) (c + 1) * spc) + 2));
                int lo = 0, hi = 0; for (long i = a; i < b; ++i) { lo = std::min<int> (lo, sm->pcm[(size_t) i]); hi = std::max<int> (hi, sm->pcm[(size_t) i]); }
                const int up = std::min (27, (int) std::floor (hi * 45.5 / 32768.0)), dn = std::min (27, (int) std::floor (-lo * 45.5 / 32768.0));
                s.fill (28 + 2 * c, 153 - up, 2, up + dn + 1, White);
            }
            if (sm->susE < words && n < sm->susE) s.fill (28 + 2 * (int) ((double) sm->susE / spc), 127, 2, 26, White);     // End marker (data stops before "End")
        }
        else { dash (7, 28, 7); dash (8, 30, 5); s.text (9, 35, "-", White); s.text (10, 35, "-", White); }
    }
}

void Ui::drawSampleExtras (Screen& s) const
{
    if (pageId == "LoopSmooth") { drawQsLoop (s); return; }
    if (pageId == "Truncate" && ! ((trSearch || tsSearch) && loopSample() >= 0)) { drawTruncate (s); return; }
    if (pageId == "AreaErase" && loopSample() >= 0 && ! trSearch && ! tsSearch) { drawTruncate (s); return; }
    if (isSampleOpPage())
    {
        drawSampleOp (s); drawOpMsg (s);
        if (opBoxAt (mx, my)) { s.fill (26, 126, 588, 1, Magenta); s.fill (26, 181, 588, 1, Magenta); s.fill (26, 126, 2, 56, Magenta); s.fill (612, 126, 2, 56, Magenta); }   // violet outer frame while the mouse is on the box (capture 13:52; Rule 4 for D.Filter / Rate Convert)
        if (inWaveLike() && ! tsSearch && loopSample() >= 0)
        {
            drawInHover (s);
            if (overlay == Overlay::None && ! ascii && ! selSample && (my / kCellH == 4 || my / kCellH == 6 || my / kCellH == 10) && mx / kCellW >= 9 && mx / kCellW < 30)      // capture 13.12. 11:44: mouse over the source name = white bar cols 9-29, text blue, Dec/Inc (Destin the same, Rule 4)
            {
                const int row = my / kCellH, slot = row == 4 ? loopSample() : row == 6 ? inSlot1() : inSlot2(), n1 = slot + 1;
                s.cellFill (row, 9, 21, 1, White);
                s.text (row, 9, std::string ("[") + (n1 < 10 ? "  " : n1 < 100 ? " " : "") + std::to_string (n1) + "]", Blue); s.text (row, 14, mem().samples[(size_t) slot].name.substr (0, 16), Blue);
            }
            if (plZone == 15 && plGrp >= 0 && plSmp >= 0)                                             // play display: red bar in the play bar from the start of the range to the position, red line in the strip (as Time Stretch)
            {
                const auto& m = mem().samples[(size_t) plSmp]; const double spc = (double) std::max (1L, m.blocks * 4608L) / 231.0; const int d = 40 * plGrp;
                auto px = [&] (long p) { return std::max (32, std::min (491, 32 + 2 * (int) ((double) p / spc))); };
                const int xa = px (plA), xb = px ((long) plPos);
                s.fill (std::min (xa, xb), 127 + d, std::max (2, std::abs (xb - xa) + 2), 2, Red); s.fill (xb, 132 + d, 2, 19, Red);
            }
            if (overlay == Overlay::None && ! ascii && ! selSample)                                       // violet frame of the yellow box under the mouse (Rule 5)
            {
                int g = 0; const int z = inZone (mx, my, g);
                if (z >= 0)
                {
                    const int d = 40 * g; struct R { int x, y, w, h; }; const R r[4] = { { 30, 113 + d, 465, 12 }, { 30, 126 + d, 465, 5 }, { 30, 130 + d, 465, 22 }, { 10, 131 + d, 15, 21 } };
                    const R q = r[z]; s.fill (q.x, q.y, q.w, 1, Magenta); s.fill (q.x, q.y + q.h - 1, q.w, 1, Magenta); s.fill (q.x, q.y, 2, q.h, Magenta); s.fill (q.x + q.w - 2, q.y, 2, q.h, Magenta);
                }
            }
        }
        return;
    }
    if (pageId == "LoopSmooth")
    {
        s.text (4, 0, "\004", Cyan); s.text (4, 1, "[  1]", White); s.text (4, 6, sampName.empty() ? "-" : sampName, White);
        s.text (5, 1, "Length:", Cyan); s.field (5, 8, 7, "0,0sec", Cyan, -1, Align::Right); s.text (5, 15, "/301,0sec", Cyan);
        s.text (5, 27, "Orig Key:", Cyan); s.text (6, 28, "Rate:", Cyan);
        s.text (7, 0, "\xc2", Red); s.text (7, 2, "Start", Cyan);                                          // red dot = the point that is edited
        for (int r = 7; r <= 11; ++r) s.field (r, 14, 7, "0", White, -1, Align::Right);
        s.field (13, 14, 7, "1", White, -1, Align::Right);
        s.field (7, 36, 3, "Alt", White, -1, Align::Right);
        for (int r = 8; r <= 11; ++r) s.field (r, 36, 3, "0", White, -1, Align::Right);
        s.field (13, 36, 3, "1", White, -1, Align::Right);
        graphBox (s, 33, 112, 478, 19);                                                            // overview
        graphBox (s, 33, 136, 478, 18); graphBox (s, 10, 138, 18, 14);                            // wave strip + zoom box
        graphBox (s, 33, 156, 478, 34); graphBox (s, 10, 156, 18, 34);                            // detail graph
        s.fill (34, 124, 476, 1, Yellow); s.fill (34, 139, 476, 1, Yellow);                       // level lines of the graphs (empty sample)
        s.fill (40, 158, 2, 30, Yellow); s.fill (40, 158, 462, 1, Yellow); s.fill (500, 158, 2, 30, Yellow);
        s.text (15, 32, "[ --- ]", White);
        s.text (17, 33, "[ Fast]", White); s.text (18, 33, "[Point]", White);
        s.text (19, 33, "[X:---]", White); s.text (20, 33, "[Y:---]", White); s.text (21, 33, "[L:---]", White);
        s.fill (524, 172, 114, 1, Cyan); s.fill (524, 187, 114, 1, Cyan); s.fill (524, 172, 2, 16, Cyan); s.fill (636, 172, 2, 16, Cyan);
        s.text (22, 33, "W.Graph", Cyan);
    }
    else if (pageId == "Sampling")
    {
        const bool idle = sampSt == SampSt::Idle;
        const bool hovName = idle && overlay == Overlay::None && ! ascii && ! selSample && ! svDialog() && mx >= 16 && mx < 352 && my >= 32 && my < 40;
        const int freeSlot = freeSlotIdx();
        const int slot = smpTarget >= 0 ? smpTarget : freeSlot;                                                                             // the slot shown in the name line
        const bool filled = slotFilled (slot);                                                                              // a stored sample sits there
        int n = slot + 1;
        if (selSample && selCur >= 0) { const auto o = selOrder(); n = selCur < (int) o.size() ? o[(size_t) selCur] + 1 : selCur + 1; }
        const Col tc = hovName ? Blue : idle ? White : Cyan;
        if (idle)
        {
            s.text (4, 0, "\004", Cyan);
            if (onSampSym (mx, my)) symbolHover (s, 32);              // mouse over: framed, symbol filled
        }
        if (hovName) s.cellFill (4, 1, 21, 1, White);                                                                                       // mouse over the name: grey bar, blue text (screenshot)
        s.text (4, 1, std::string ("[") + (n < 10 ? "  " : n < 100 ? " " : "") + std::to_string (n) + "]", tc);
        if (idle && filled && smpTarget >= 0) s.text (4, 6, mem().samples[(size_t) smpTarget].name.substr (0, 16), tc);
        else if ((idle && smpTarget >= 0) || sampName.empty()) { s.text (4, 6, "-", tc); s.text (4, 9, ":", tc); s.field (4, 19, 3, std::to_string (n), tc, -1, Align::Right); }      // empty slot: "-   :" and its number
        else s.text (4, 6, sampName, tc);
        if (sampSt != SampSt::Idle)
        {
            s.frame (506, 37, 124, 14, Cyan); s.text (5, 32, smpLoopOneShot ? "OneShot" : "Forward", Cyan);      // measured on a screenshot of a real S-760 (armed)
            if (sampSt == SampSt::Done)
            {
                if (! smpMono) s.text (4, 20, "-L", Cyan);
                s.fill (30, 117, 577, 74, Yellow); s.fill (31, 118, 575, 72, Black);                                  // measured on a screenshot of a real S-760
                const int cy = 153;
                s.fill (31, cy, 575, 1, White);
                for (int i = 0; i + 1 < 575 && i < (int) waveMax[0].size(); i += 2)                           // 2 columns = 1 screen pixel
                {
                    const size_t j = (size_t) i, k = std::min (j + 1, waveMax[0].size() - 1);
                    const double mx2 = std::max (waveMax[0][j], waveMax[0][k]), mn2 = std::min (waveMin[0][j], waveMin[0][k]);
                    const int y0 = std::max (120, std::min (188, cy - (int) std::lround (mx2 * 33)));
                    const int y1 = std::max (120, std::min (188, cy - (int) std::lround (mn2 * 35)));
                    s.fill (32 + i, std::min (y0, y1), 2, std::max (1, std::max (y0, y1) - std::min (y0, y1) + 1), White);
                }
                if (smpSpanB > smpSpanA) s.fill (31 + smpSpanA, 117, smpSpanB - smpSpanA, 3, Green);                  // selected region [Start-End]
            }
            else
            {
                const bool recing = sampSt == SampSt::Working && rec->state() == Recorder::Rec, waiting = sampSt == SampSt::Working && ! recing;
                if (sampSt == SampSt::Armed) { s.text (15, 9, "[", Yellow); s.text (15, 11, std::string (18, '-'), Yellow); s.text (15, 29, "]", Yellow); }
                else if (waiting)
                {
                    s.text (15, 9, "[", Yellow); s.text (15, 10, smpSrc ? "Wait Trigger(MIDI)" : "Wait Trigger(Level)", White); s.text (15, 29, "]", Yellow);
                    s.text (8, 9, "[ Mouse Button info ]", Green); s.text (10, 12, "Right: Cancel", Green);
                }
                else
                {
                    static const char* fr[3] = { "\x93\x94\x93", "\x91\x91\x91", "\x91\x92\x91" };               // animated arrows (3 frames measured)
                    s.text (15, 9, "[", Yellow); s.text (15, 11, "Now Working", White); s.text (15, 25, fr[(smpAnim / 5) % 3], Cyan); s.text (15, 29, "]", Yellow);
                    const int nm = rec->marks();
                    s.text (16, 17, std::string ("Mark[") + (nm > 0 ? '*' : '-') + (nm > 1 ? '*' : '-') + "]", Cyan);
                }
                s.fill (94, 145, 436, 39, Black); s.fill (96, 146, 432, 37, Blue);                                      // level meter as on the idle page
                s.text (20, 8, "LEFT", Yellow); s.text (21, 8, "RIGHT", Yellow);
                {   // red bar at the left of the box: time elapsed since sampling began (frame; filled from below)
                    s.fill (100, 148, 16, 1, Red); s.fill (100, 179, 16, 1, Red); s.fill (100, 148, 2, 32, Red); s.fill (114, 148, 2, 32, Red);
                    if (recing)
                    {
                        const double tot = std::max (0.1, smpTimeEff() / 10.0), fr2 = std::min (1.0, rec->elapsedSec() / tot);
                        const int h = (int) std::lround (32 * fr2); s.fill (100, 180 - h, 16, h, Red);
                    }
                }
                drawMeters (s);
                if (smpType < 2 && smpSrc == 0 && ! (sampSt == SampSt::Working && rec->state() == Recorder::Rec))      // red threshold arrow (Level trigger)
                {
                    const int cx = 232 + 16 * (int) std::lround (smpThr * 15.0 / 127.0);
                    s.textPx (cx - 8, 152, "\x94", Red, kCellW);
                }
            }
            if (! smpMsg.empty()) s.text (12, 10, smpMsg, Yellow);
            return;
        }
        static const char* labL[6] = { "Mode", "Orig Key", "Freq", "Time", "Pre-Trig", "Normalize" };
        static const char* labR[5] = { "Input", "Type", "Trigger", "Threshold", "Digital ATT" };
        int hl = -1;                                                                                  // highlighted field: only the hovered one (screenshots of the real unit)
        { const int f = envFieldAt (mx, my); if (f >= 100 && f <= 110) hl = f; }
        if (selSample || ascii || quickSamp) hl = -1;
        if (hl >= 100 && hl <= 105) { s.cellFill (7 + hl - 100, 2, 17, 1, White); s.text (7 + hl - 100, 2, labL[hl - 100], Black); if (hl == 102) s.text (9, 15, "KHz", Black); }
        if (hl >= 106 && hl <= 110) { s.cellFill (7 + hl - 106, 22, 16, 1, White); s.text (7 + hl - 106, 22, labR[hl - 106], Black); }
        auto val = [&] (int row, int col, int w, const std::string& str, int id, Col normal = White)
        {
            const bool h = id == hl || (id >= 112 && id == envFieldAt (mx, my) && ! selSample && ! ascii);
            s.field (row, col, w, str, h ? Black : normal, h ? White : -1, Align::Right);
        };
        auto f1 = [] (double x) { char b[32]; std::snprintf (b, sizeof b, "%.1f", x); std::string r = b; if (r.size() > 1 && r[0] == '0') r.erase (0, 1); return r; };
        static const char* kFreq[6] = { "48", "44.1", "32", "24", "22.05", "16" };
        static const char* kType[4] = { "OneWay", "Auto", "Manual", "Prev" };
        const int tt = smpTimeEff();
        const double fr = freeSec(), used = tt / 10.0 * smpCost();
        s.field (5, 20, 5, f1 (std::max (0.0, fr - used)), Cyan, -1, Align::Right); s.text (5, 25, "sec/", Cyan);
        s.field (5, 30, 5, f1 (fr), Cyan, -1, Align::Right); s.text (5, 35, "sec", Cyan);
        val (7, 12, 6, smpMono ? "Mono" : "Stereo", 100);
        val (8, 12, 6, noteName (smpKey), 101);
        val (9, 10, 5, kFreq[std::max (0, std::min (5, smpFreq))], 102);
        val (10, 13, 5, f1 (tt / 10.0), 103);
        val (11, 13, 5, smpType == 0 || smpType == 3 ? "---" : f1 (smpPreH / 100.0), 104);
        val (12, 13, 5, smpNormOff ? "Off" : "On", 105);
        val (7, 31, 7, "Analog", 106);
        val (8, 31, 7, kType[std::max (0, std::min (3, smpType))], 107);
        val (9, 31, 7, smpSrc ? "MIDI" : "Level", 108);
        val (10, 31, 7, smpType >= 2 ? "---" : std::to_string (smpThr), 109);
        val (11, 31, 7, smpAtt == 4 ? "0" : (kAttDb (smpAtt) > 0 ? "+" : "") + std::to_string (kAttDb (smpAtt)), 110);
        val (14, 2, 8, eqBypass ? "[BYPASS]" : "[EQ ON ]", 111);
        if (! smpMsg.empty()) s.text (18, 2, smpMsg, Yellow);
        for (int r = 0; r < 2; ++r)
        {
            const double hf = kEqHFz (eqHF[r]); char b[16];
            if (hf < 1000) std::snprintf (b, sizeof b, "%d", (int) hf); else { std::snprintf (b, sizeof b, "%.1fk", hf / 1000.0); for (char* q = b; *q; ++q) if (*q == '.') *q = ','; }       // photo: "6,0k" (the point is the narrow comma glyph)
            auto eqv = [&] (int col, int w, const std::string& str, int id)
            {
                const bool h = id == hl || (id == envFieldAt (mx, my) && ! selSample && ! ascii);
                s.field (15 + r, col, w, eqCodes (str), h ? Black : White, h ? White : -1, Align::Right);
            };
            eqv (15, 5, b, 112 + 4 * r);
            eqv (22, 4, std::to_string (eqHG[r]), 113 + 4 * r);
            eqv (28, 4, std::to_string ((int) kEqLFz (eqLF[r])), 114 + 4 * r);
            eqv (35, 3, std::to_string (eqLG[r]), 115 + 4 * r);
        }
        s.fill (94, 145, 436, 39, Black); s.fill (96, 146, 432, 37, Blue);                              // level meters: frame like the keyboard frame, two rows of dots
        s.text (20, 8, "LEFT", Yellow); s.text (21, 8, "RIGHT", Yellow);
        drawMeters (s);
        if ((hl == 108 || hl == 109) && smpType < 2)                                                                  // red threshold arrow above the meter (shown while the Threshold is edited)
        {
            const int cx = 232 + 16 * (int) std::lround (smpThr * 15.0 / 127.0);
            s.textPx (cx - 8, 152, "\x94", Red, kCellW);
        }
    }
}

// level meters of the Sampling page: 16 dots per channel, lit dots green, the last one red when the input clips
// Input EQ values of the Sampling page are drawn with the small digit sets of the OS font plane 0x80-0xFF (FontS760Hi): 0xE0+d = digit, 0xD0+d = ".d" (decimal point + digit
// in ONE cell), 0xDC = k, 0xDA = '-', 0xDB = '+'. Verified against photo 4afcde6b: "6.0k" = E6 D0 DC in cells 17-19, "120" = E1 E2 E0 in cells 29-31, every ink position matches.
static std::string eqCodes (const std::string& str)
{
    std::string o;
    for (size_t i = 0; i < str.size(); ++i)
    {
        const char c = str[i];
        if ((c == '.' || c == ',') && i + 1 < str.size() && str[i + 1] >= '0' && str[i + 1] <= '9') { o += (char) (0xD0 + (str[i + 1] - '0')); ++i; }
        else if (c >= '0' && c <= '9') o += (char) (0xE0 + (c - '0'));
        else if (c == 'k') o += (char) 0xDC;
        else if (c == '-') o += (char) 0xDA;
        else if (c == '+') o += (char) 0xDB;
        else o += c;
    }
    return o;
}

void Ui::drawMeters (Screen& s) const
{
    // measured on a photo of a real S-760: 17 positions, a lit position is a cyan box with a dark dot, an unlit one only the dark dot;
    // a white box marks the peak (it falls back slowly)
    const int x0 = 228, y0 = 161;
    for (int r = 0; r < 2; ++r)
    {
        const float pk = r == 0 ? rec->levelL() : rec->levelR();
        const int n = Recorder::lit (pk), hold = r == 0 ? smpPkL : smpPkR;
        for (int k = 0; k <= 16; ++k)
        {
            const bool lit = k <= n, mark = hold > 0 && k == hold && hold >= n;
            const int row = (y0 - 1) / 8 + r, col = (x0 - 4) / 16 + k;                                   // cell grid: x 224 + 16 k, y 160 + 8 r
            if (lit || mark)
            {
                const bool clip = lit && k == 16 && pk >= 0.999f;
                s.text (row, col, "\x95", clip ? Red : mark && ! lit ? White : Cyan);                    // ROM glyph 0x95 = box (12 x 6 px, 2 px sides, 1 row top/bottom)
            }
            s.text (row, col, "\x9f", Black);                                                           // ROM glyph 0x9f = dot (4 x 2 px), in the box when lit
        }
    }
}

// ring and sun of the MIDI Filter page (photo): 7 x 5 / 7 x 7 screen pixels (2 columns x 1 row each); the ROM glyphs of these codes are taken by the narrow numbers
static void mfShape (Screen& s, int x0, int y0, const char* const* rows, int n, Col c, Col centre)
{
    for (int r = 0; r < n; ++r)
        for (int k = 0; k < 7; ++k)
        {
            const char ch = rows[r][k];
            if (ch == 'X') s.fill (x0 + 2 * k, y0 + r, 2, 1, c);
            else if (ch == 'Y') s.fill (x0 + 2 * k, y0 + r, 2, 1, centre);
        }
}
static void mfRing (Screen& s, int row, int col, Col c)
{
    static const char* const r[5] = { ".XXXXX.", "XX...XX", "XX...XX", "XX...XX", ".XXXXX." };
    mfShape (s, col * kCellW + 2, row * kCellH + 2, r, 5, c, c);
}
static void mfSun (Screen& s, int row, int col, Col c, Col centre)
{
    static const char* const r[7] = { "...X...", ".X.X.X.", "..YYY..", "XXYYYXX", "..YYY..", ".X.X.X.", "...X..." };
    mfShape (s, col * kCellW + 2, row * kCellH + 1, r, 7, c, centre);
}

static const int kMfRow[9] = { 7, 8, 9, 10, 11, 12, 13, 15, 16 };
static const int kMfMax[9] = { 1, 1, 1, 1, 2, 1, 2, 1, 7 };

int Ui::mfFieldAt (int x, int y) const
{
    if (pageId != "MidiFilter" || overlay != Overlay::None || x < 0) return -1;
    const int r = y / kCellH, c = x / kCellW;
    for (int i = 0; i < 9; ++i) if (r == kMfRow[i] && c >= 5 && c <= 38) { const int k = (c - 5) / 2; return i * 17 + std::min (16, k); }
    return -1;
}

bool Ui::mfEdit (int id, int dir)
{
    if (id < 0) return false;
    const int i = id / 17, k = id % 17;
    auto cl = [] (int v, int hi) { return v < 0 ? 0 : v > hi ? hi : v; };
    bool ch = false;
    if (k < 16) { const int o = mfv[i][k]; mfv[i][k] = cl (o + dir, kMfMax[i]); ch = mfv[i][k] != o; }
    else { const int v = cl (mfv[i][0] + dir, kMfMax[i]); for (int q = 0; q < 16; ++q) { ch = ch || mfv[i][q] != v; mfv[i][q] = v; } }       // All: every channel gets the stepped value of channel 1 (guessed)
    return ch;
}

void Ui::drawMidiFilter (Screen& s) const
{
    drawPerformHeader (s);
    s.cellFill (6, 0, 40, 1, Yellow);
    s.text (6, 1, "Ch.", Blue);
    for (int k = 0; k < 16; ++k)                                              // channel numbers in small digits (11 px pitch)
    {
        std::string g; for (char ch : std::to_string (k + 1)) g += (char) (6 + (ch - '0'));                    // bold narrow digits (photo), two digits 11 px apart
        s.textPx ((7 + 2 * k) * kCellW - 14 - 11 * ((int) g.size() - 1), 6 * kCellH, g, Blue, 11);
    }
    s.textPx (589, 6 * kCellH, "All", Blue, 10);
    static const char* lab[9] = { "Prog", "Bend", "Mod", "Hold", "A.T", "Vol", "Pan", "P.L", "Vel" };
    const int hov = mfFieldAt (mx, my);
    for (int i = 0; i < 9; ++i)
    {
        s.text (kMfRow[i], 1, lab[i], Yellow);
        for (int k = 0; k < 16; ++k)
        {
            const int v = mfv[i][k];
            const std::string t = v == 0 ? "-" : i == 4 ? (v == 1 ? "C" : "P") : i == 6 ? (v == 1 ? "C" : "D") : i == 8 ? std::to_string (v) : "";
            const bool hv = hov == i * 17 + k;
            if (hv) s.cellFill (kMfRow[i], 5 + 2 * k, 2, 1, White);
            if (t.empty()) mfRing (s, kMfRow[i], 6 + 2 * k, hv ? Blue : White);
            else s.field (kMfRow[i], 5 + 2 * k, 2, t, hv ? Blue : White, -1, Align::Right);
        }
        if (hov == i * 17 + 16) s.cellFill (kMfRow[i], 37, 2, 1, White);
        mfSun (s, kMfRow[i], 38, hov == i * 17 + 16 ? Blue : White, hov == i * 17 + 16 ? Blue : Yellow);
    }
    drawKeys (s, { "---", "---", "---", "---", "VolInfo" });
}

// ---- Quick Load (Perform > Quick Load) and Q-Load Select ----
void Ui::qlInit() { for (auto& l : qlList) l.assign (32, QlEntry()); }

int Ui::qlRowAt (int x, int y) const
{
    if ((pageId != "QuickLoad" && pageId != "QLoadSel") || overlay != Overlay::None || x < 0 || y < 0) return -1;
    const int r = y / 8, c = x / 16;
    return r >= 8 && r <= 23 && c >= 4 && c <= 19 ? r - 8 : -1;
}

bool Ui::qlTargetAt (int x, int y) const { return pageId == "QuickLoad" && overlay == Overlay::None && x >= 0 && y >= 0 && y / 8 == 5 && x / 16 >= 1 && x / 16 <= 18; }

void Ui::qlSort()
{
    auto& l = qlList[qlTarget];
    std::stable_sort (l.begin(), l.end(), [] (const QlEntry& a, const QlEntry& b) { if (a.used != b.used) return a.used; return (a.id + a.name) < (b.id + b.name); });
    qlMark[qlTarget] = 0;
}

void Ui::qlDelete()
{
    auto& l = qlList[qlTarget];
    const bool any = qlMark[qlTarget] != 0;
    for (int i = 31; i >= 0; --i)
        if (any ? ((qlMark[qlTarget] >> i) & 1 && i < 16) : i == qlCur) { l.erase (l.begin() + i); l.push_back (QlEntry()); }
    qlMark[qlTarget] = 0;
}

// a sub volume with the given patches (and their partials / samples), renumbered; perf >= 0: that performance too
static DiskVolume subVolume (const DiskVolume& v, const std::vector<int>& patches, int perf)
{
    DiskVolume o; o.id = v.id; o.name = v.name; o.keyOnMode = v.keyOnMode;
    std::map<int, int> tm, pm, sm;
    for (int p : patches)
    {
        if (p < 0 || p >= (int) v.patchKey.size() || tm.count (p)) continue;
        tm[p] = (int) o.patchKey.size();
        auto km = v.patchKey[(size_t) p];
        for (auto& e : km)
        {
            if (e < 0 || e >= (int) v.partials.size()) { e = -1; continue; }
            if (! pm.count (e))
            {
                auto pa = v.partials[(size_t) e];
                for (int k = 0; k < 4; ++k)
                {
                    const int s = pa.smp[k];
                    if (s < 0 || s >= (int) v.samples.size()) { pa.smp[k] = -1; continue; }
                    if (! sm.count (s)) { sm[s] = (int) o.samples.size(); auto x = v.samples[(size_t) s]; x.startBlock = 0; o.samples.push_back (std::move (x)); }
                    pa.smp[k] = sm[s];
                }
                pm[e] = (int) o.partials.size(); o.partials.push_back (std::move (pa));
            }
            e = (int16_t) pm[e];
        }
        o.patchKey.push_back (km);
        o.patchNames.push_back (p < (int) v.patchNames.size() ? v.patchNames[(size_t) p] : std::string (16, ' '));
        o.patchInfo.push_back (p < (int) v.patchInfo.size() ? v.patchInfo[(size_t) p] : DiskVolume::PatchInfo());
        o.patchPc.push_back (p < (int) v.patchPc.size() ? v.patchPc[(size_t) p] : 0);
    }
    if (perf >= 0 && perf < (int) v.perfMaps.size())
    {
        auto m = v.perfMaps[(size_t) perf];
        for (int q = 0; q < 16; ++q) m.patch[q] = m.patch[q] >= 0 && tm.count (m.patch[q]) ? tm[m.patch[q]] : -1;
        o.perfMaps.push_back (m); o.perfNames.push_back (perf < (int) v.perfNames.size() ? v.perfNames[(size_t) perf] : std::string (16, ' ')); o.hasMap = true;
    }
    o.nPerf = (int) o.perfNames.size(); o.nPatch = (int) o.patchNames.size(); o.nPartial = (int) o.partials.size(); o.nSample = (int) o.samples.size();
    for (const auto& x : o.samples) o.usedSec += x.sec;
    return o;
}

bool Ui::qlFind (const QlEntry& e, int target, DiskVolume& out) const
{
    auto tr = [] (std::string s) { while (! s.empty() && s.back() == ' ') s.pop_back(); return s; };
    auto same = [&] (const std::string& id, const std::string& nm) { return tr (id) == tr (e.id) && tr (nm) == tr (e.name); };
    if (target == 0)
    {
        if (e.scsi >= 0 && e.scsi <= 6) if (const RolandHd* h = rolandAt (e.scsi))
            for (int i = 0; i < (int) h->vols.size(); ++i) if (same (h->vols[(size_t) i].id, h->vols[(size_t) i].name)) return h->loadVolume (i, out);
        if (diskOk()) for (const auto& v : floppy.volumes) if (same (v.id, v.name)) { out = v; return true; }
        return false;
    }
    if (! diskOk()) return false;
    for (const auto& v : floppy.volumes)
    {
        const auto& names = target == 1 ? v.perfNames : v.patchNames;
        for (size_t i = 0; i < names.size(); ++i)
        {
            const std::string& n = names[i];
            if (! same (n.size() > 3 ? n.substr (0, 3) : n, n.size() > 4 ? n.substr (4) : "")) continue;
            std::vector<int> pl;
            if (target == 2) pl.push_back ((int) i);
            else if (i < v.perfMaps.size()) for (int q = 0; q < 16; ++q) pl.push_back (v.perfMaps[i].patch[q]);
            out = subVolume (v, pl, target == 1 ? (int) i : -1);
            return true;
        }
    }
    return false;
}

void Ui::qlLoad()
{
    std::vector<int> rows;
    for (int r = 0; r < 16; ++r) if ((qlMark[qlTarget] >> r) & 1u) rows.push_back (r);
    if (rows.empty()) rows.push_back (qlCur);                                                    // manual: the sound at the cursor
    int done = 0; bool miss = false;
    for (int r : rows)
    {
        if (r < 0 || r >= (int) qlList[qlTarget].size() || ! qlList[qlTarget][(size_t) r].used) continue;
        DiskVolume src;
        if (! qlFind (qlList[qlTarget][(size_t) r], qlTarget, src)) { miss = true; continue; }
        if (! memLoaded) { memVol = DiskVolume(); memVol.hasMap = false; memLoaded = true; }
        const int perfBefore = (int) memVol.perfMaps.size();
        if (memVol.samples.empty() && memVol.patchKey.empty()) memVol = src; else appendVolume (memVol, src, 0);
        ldIntSec = std::max (0.0, ldIntSec - src.usedSec);                                        // manual: too little room -> loaded incompletely (not simulated)
        if (qlTarget != 2 && (int) memVol.perfMaps.size() > perfBefore) selectPerf (perfBefore);
        ++done;
    }
    qlMark[qlTarget] = 0;
    if (done == 0) { qlMsg = miss ? "Drive Not Ready" : ""; qlMsgMs = 0; return; }             // wording GUESS
    curPartial = 0;
    if (onSound) onSound (std::make_shared<const DiskVolume> (memVol));
    sendAllParts(); publishParts();
    if (onMemStore) onMemStore();
    qlMsg = "Complete"; qlMsgMs = 0;
}

int Ui::qsDrive() const
{
    const auto dl = driveList();
    if (diskCd >= 0 && diskCd < (int) dl.size()) return diskCd;
    for (size_t i = 0; i < dl.size(); ++i) if (! dl[i].files.empty()) return (int) i;
    return 1;
}

static double patchSecs (const DiskVolume& v, const std::vector<int>& patches)
{
    std::set<int> sm;
    for (int p : patches)
        if (p >= 0 && p < (int) v.patchKey.size())
            for (int k = 0; k < 88; ++k) { const int pi = v.patchKey[(size_t) p][(size_t) k]; if (pi >= 0 && pi < (int) v.partials.size()) for (int q = 0; q < 4; ++q) if (v.partials[(size_t) pi].smp[q] >= 0) sm.insert (v.partials[(size_t) pi].smp[q]); }
    double sec = 0; for (int i : sm) if (i < (int) v.samples.size()) sec += v.samples[(size_t) i].sec;
    return sec;
}

std::vector<Ui::QlEntry> Ui::qsEntries() const
{
    std::vector<QlEntry> e;
    const auto dl = driveList();
    const int d = qsDrive();
    if (d < 0 || d >= (int) dl.size()) return e;
    const Drv& dr = dl[(size_t) d];
    const int scsi = dr.label.compare (0, 2, "HD") == 0 ? dr.label[2] - '0' : 0;
    if (qlTarget == 0) { for (const auto& f : dr.files) e.push_back ({ f.id, f.name, f.time, scsi, true }); return e; }
    if (dr.label.compare (0, 3, "IMG") != 0 || ! diskOk()) return e;
    for (const auto& v : floppy.volumes)
    {
        const auto& names = qlTarget == 1 ? v.perfNames : v.patchNames;
        for (size_t i = 0; i < names.size(); ++i)
        {
            const std::string& n = names[i];
            std::vector<int> pl;
            if (qlTarget == 2) pl.push_back ((int) i);
            else if (i < v.perfMaps.size()) for (int q = 0; q < 16; ++q) pl.push_back (v.perfMaps[i].patch[q]);
            QlEntry q; q.id = n.size() > 3 ? n.substr (0, 3) : n; q.name = n.size() > 4 ? n.substr (4) : ""; q.time = timeStr (patchSecs (v, pl)); q.scsi = scsi; q.used = true;
            e.push_back (q);
        }
    }
    return e;
}

static const char* const kQlTg[3] = { "Volume", "Perform", "Patch" };

void Ui::drawQuickLoad (Screen& s) const
{
    const bool th = qlTargetAt (mx, my);
    if (th) s.cellFill (5, 1, 18, 1, White);
    s.text (5, 1, "Target:", th ? Blue : Yellow); s.text (5, 8, kQlTg[qlTarget], th ? Blue : White);
    s.cellFill (7, 0, 30, 1, Yellow); s.text (7, 4, "Name", Blue); s.text (7, 21, "Time", Blue); s.text (7, 26, "ID", Blue);
    s.cellFill (7, 31, 9, 1, Yellow); s.field (7, 31, 9, "Int.", Blue, -1, Align::Center);
    { char buf[32]; std::snprintf (buf, sizeof buf, "%.1f", std::max (0.0, ldIntSec)); for (char* q = buf; *q; ++q) if (*q == '.') *q = ',';
      s.field (8, 31, 9, std::string (buf) + "sec", Cyan, -1, Align::Right); }
    const int hr = qlRowAt (mx, my);
    const auto& l = qlList[qlTarget];
    for (int i = 0; i < 16; ++i)
    {
        const int r = 8 + i; const QlEntry& e = l[(size_t) i];
        s.field (r, 1, 2, std::to_string (i + 1), White, -1, Align::Right);
        s.textPx (48, r * kCellH, ":", White);                                          // colon after the number (user 19.12.)
        if ((qlMark[qlTarget] >> i) & 1) s.text (r, 0, "\x90", White);
        if (i == hr) s.cellFill (r, 4, 16, 1, White);
        const Col c = i == hr ? Blue : White;
        if (e.used) { s.text (r, 4, e.id.substr (0, 3), c); s.text (r, 8, e.name.substr (0, 12), c); } else s.text (r, 4, "-", c);
        s.text (r, 7, ":", c);
        s.field (r, 22, 3, e.used ? e.time : "0,0", White, -1, Align::Right);
        s.text (r, 26, "[", White); s.text (r, 27, e.used ? std::to_string (e.scsi) : "-", White); s.text (r, 28, "]", White);
    }
    drawKeys (s, { std::string ("\001") + kQlTg[qlTarget], "---", " Load", "SortABC", "Delete" });
    if (! qlMsg.empty()) { s.textPx (26, 16, "!!", Red, 8); s.text (2, 3, qlMsg, Red); }               // after F3 Load (look GUESS, like Listen Delete)
}

void Ui::drawQLoadSel (Screen& s) const
{
    const auto dl = driveList();
    const int d = qsDrive();
    const Drv* dr = d >= 0 && d < (int) dl.size() ? &dl[(size_t) d] : nullptr;
    static const char* const tg[3] = { "Volm", "Perf", "Pach" };
    s.text (5, 1, std::string ("TG[") + tg[qlTarget] + "]", Yellow); s.text (5, 11, "ID[All]", Yellow); s.text (5, 20, "CD[", Yellow);
    s.text (5, 23, dr ? dr->label : "-1:No Drive     ", White); s.text (5, 39, "]", Yellow);
    const auto e = qsEntries();
    s.cellFill (7, 0, 30, 1, Yellow); s.field (7, 1, 8, std::to_string (e.size()) + "files", Blue, -1, Align::Right); s.text (7, 23, "Time", Blue); s.text (7, 28, "P#", Blue);
    const int hr = qlRowAt (mx, my);
    for (int i = 0; i < 16 && i < (int) e.size(); ++i)
    {
        const int r = 8 + i;
        s.field (r, 2, 2, std::to_string (i + 1), White, -1, Align::Right);
        s.textPx (64, r * kCellH, ":", White);                                          // colon after the number (user 19.12.)
        if (i == hr) s.cellFill (r, 6, 16, 1, White);
        const Col c = i == hr ? Blue : White;
        s.text (r, 6, e[(size_t) i].id + ":" + e[(size_t) i].name, c);
        s.field (r, 24, 3, e[(size_t) i].time, White, -1, Align::Right);
        if (qlTarget == 0) s.text (r, 28, "--", White);
    }
    char buf[32];
    s.cellFill (7, 31, 9, 1, Yellow); s.field (7, 31, 9, "Int.", Blue, -1, Align::Center);
    std::snprintf (buf, sizeof buf, "%.1f", std::max (0.0, ldIntSec)); for (char* q = buf; *q; ++q) if (*q == '.') *q = ',';
    s.field (8, 31, 9, std::string (buf) + "sec", Cyan, -1, Align::Right);
    s.cellFill (9, 31, 9, 1, Yellow); s.field (9, 31, 9, "Disk", Blue, -1, Align::Center);
    std::snprintf (buf, sizeof buf, "%.1f", dr ? dr->freeSec : 0.0); for (char* q = buf; *q; ++q) if (*q == '.') *q = ',';
    s.field (10, 31, 9, std::string (buf) + "sec", Cyan, -1, Align::Right);
    s.cellFill (11, 31, 9, 1, Yellow); s.text (11, 33, "Marked", Blue);                 // photo: text from column 33, the count at column 36
    s.text (12, 36, "0", Cyan);
    drawKeys (s, { "---", "---", "---", "---", "Cancel" });
}

// ---- MIDI Monitor (Perform > Monitor, page 2) ----
static const char* const kMmTrig[8] = { "Note Off", "Note On", "Poly After", "Ctrl", "Program", "Ch After", "Bender", "Sys.Com&Ex" };

int Ui::mmFieldAt (int x, int y) const
{
    if (pageId != "MidiMonitor" || overlay != Overlay::None || x < 0 || y < 0) return -1;
    const int c = x / 16, r = y / 8;
    if (r == 5 && c >= 1 && c <= 7) return 0;
    if (r == 5 && c >= 9 && c <= 28) return 1;
    if (r == 5 && c >= 30 && c <= 38) return 2;
    if (r == 22 && c >= 1 && c <= 8) return 3;
    return -1;
}

bool Ui::mmEdit (int id, int dir)
{
    if (id == 0) { const int o = mmCh; mmCh = std::max (1, std::min (17, o + dir)); return mmCh != o; }
    if (id == 1) { const int o = mmTrig; mmTrig = std::max (0, std::min (7, o + dir)); return mmTrig != o; }
    if (id == 2) { const bool o = mmRtm; mmRtm = dir > 0; return mmRtm != o; }
    if (id == 3 && dir < 0) { setPage ("ModMon"); return true; }
    return false;
}

void Ui::mmClear() { for (int& g : mmGrid) g = -1; mmPos = 0; mmLast.clear(); }

void Ui::mmFeed (const uint8_t* m, int n)
{
    if (n < 1 || ! (m[0] & 0x80)) return;
    const uint8_t st = m[0];
    if (st >= 0xf8 && ! mmRtm) return;                                           // realtime messages only with RTM On
    if (st < 0xf0 && mmCh <= 16 && (st & 15) != mmCh - 1) return;                // channel filter
    if (mmWait)
    {
        const int t = st >= 0xf0 ? 7 : (st & 0xf0) == 0x80 || ((st & 0xf0) == 0x90 && n > 2 && m[2] == 0) ? 0 : ((st & 0xf0) - 0x80) >> 4;
        if (t != mmTrig) return;
        mmWait = false; mmRun = true;
    }
    if (! mmRun) return;
    mmLast.assign (m, m + n);
    for (int i = 0; i < n; ++i)
    {
        if (mmPos % 19 == 0) for (int k = 0; k < 19; ++k) mmGrid[mmPos + k] = -1;       // entering a row: it is blanked first (photo: the row after the newest byte is cleared)
        mmGrid[mmPos] = m[i]; mmPos = (mmPos + 1) % 209;
    }
}

void Ui::drawMidiMonitor (Screen& s) const
{
    const int hov = mmFieldAt (mx, my);
    auto hl = [&] (int id, int c0, int w) { if (hov == id) s.cellFill (5, c0, w, 1, White); };
    hl (0, 1, 7); hl (1, 9, 20); hl (2, 30, 9);
    const Col yl = Yellow, wh = White;
    s.text (5, 1, "[Ch]", hov == 0 ? Blue : yl);
    s.field (5, 5, 3, mmCh == 17 ? "All" : std::to_string (mmCh), hov == 0 ? Blue : wh, -1, Align::Right);
    s.text (5, 9, "[Trigger]", hov == 1 ? Blue : yl);
    s.text (5, 19, kMmTrig[mmTrig], hov == 1 ? Blue : wh);
    s.text (5, 30, "[RTM]", hov == 2 ? Blue : Red);
    s.field (5, 36, 3, mmRtm ? "On" : "Off", hov == 2 ? Blue : wh, -1, Align::Right);
    titledBox (s, 10, 628, 61, 162, 80, 560);
    if (mmWait) s.text (7, 6, "Waiting for Trigger", yl);
    else
    {
        s.text (7, 6, "Status:", yl); s.text (7, 24, "Data:", yl);
        if (mmLast.empty()) { s.text (7, 13, "---------", wh); s.text (7, 29, "-- --", wh); }        // OS record 0x92f74: placeholders before the first message
        if (! mmLast.empty())
        {
            const uint8_t st = mmLast[0], k = st & 0xf0;
            const char* nm = st >= 0xf0 ? "Sys.Ex" : k == 0x80 || (k == 0x90 && mmLast.size() > 2 && mmLast[2] == 0) ? "Note Off" : k == 0x90 ? "Note On" : k == 0xa0 ? "Poly After" : k == 0xb0 ? "Ctrl" : k == 0xc0 ? "Program" : k == 0xd0 ? "Ch After" : "Bender";
            s.text (7, 13, nm, wh);
            std::string d; static const char* H = "0123456789ABCDEF";
            for (size_t i = 1; i < mmLast.size() && i < 5; ++i) { if (i > 1) d += ' '; d += H[mmLast[i] >> 4]; d += H[mmLast[i] & 15]; }
            s.text (7, 29, d, wh);
        }
    }
    static const char* H = "0123456789ABCDEF";
    for (int i = 0; i < 209; ++i)
    {
        if (mmGrid[i] < 0) continue;
        const int r = 9 + i / 19, c = i % 19, b = mmGrid[i];
        const std::string hx { H[b >> 4], H[b & 15] };
        s.hexPx (18 + c * 32, r * 8, hx, b & 0x80 ? Red : wh);
    }
    drawPageBox (s, 2, hov == 3);
    drawKeys (s, { "W.Trig ", "---", " Clear", "---", "---" });
}

bool Ui::modMonPageAt (int x, int y) const { return pageId == "ModMon" && overlay == Overlay::None && x >= 0 && y >= 0 && y / 8 == 22 && x / 16 >= 1 && x / 16 <= 8; }

void Ui::drawModuleMonitor (Screen& s) const
{
    int n[16] = {}, tot = 0;
    if (voiceCount) for (int c = 0; c < 16; ++c) { n[c] = std::max (0, std::min (24, voiceCount (c))); tot += n[c]; }
    tot = std::min (24, tot);
    s.text (6, 2, "Voice", Yellow);
    for (int i = 0; i < 24; ++i)                                         // used voice = hollow square 12x6, free voice = small dot 4x2 (photo)
    {
        const int x = 10 * 16 + i * 16;
        if (i < tot) { s.fill (x + 2, 49, 12, 1, White); s.fill (x + 2, 54, 12, 1, White); s.fill (x + 2, 50, 2, 4, White); s.fill (x + 12, 50, 2, 4, White); }
        else s.fill (x + 6, 51, 4, 2, White);
    }
    auto grp = [&] (int ch0, int rowTop, int labelEnd, int colon, int barCol)
    {
        for (int k = 0; k < 4; ++k)
        {
            const int r = rowTop + k;
            s.field (r, labelEnd - 4, 4, std::to_string (ch0 + k) + "ch", Yellow, -1, Align::Right);
            s.text (r, colon, ":", Yellow);
            for (int d = 0; d < 24; ++d)                                 // voices of the channel = hollow boxes 6x6 (pitch 8), the rest = dashes
            {
                const int x = barCol * 16 + d * 8 + 2;
                if (d < n[ch0 + k - 1]) { s.fill (x, r * 8 + 1, 6, 1, White); s.fill (x, r * 8 + 6, 6, 1, White); s.fill (x, r * 8 + 2, 2, 4, White); s.fill (x + 4, r * 8 + 2, 2, 4, White); }
                else s.fill (x, r * 8 + 6, 6, 1, White);
            }
        }
    };
    grp (1, 9, 6, 6, 7); grp (5, 14, 6, 6, 7);
    grp (9, 9, 25, 25, 26); grp (13, 14, 25, 25, 26);
    drawPageBox (s, 1, modMonPageAt (mx, my));
}

// Load IMG: not a page of the real S-760 - the standalone's way to put a disk image (.IMG / .OUT) into the floppy drive FDD
void Ui::drawLoadImg (Screen& s) const
{
    s.text (5, 2, "File", Yellow);   s.text (5, 10, diskOk() ? floppy.fileName : "(no image)", diskOk() ? White : Cyan);
    s.text (6, 2, "Label", Yellow);  {
        std::string lb; for (char ch : floppy.label) if (! (ch == ' ' && ! lb.empty() && lb.back() == ' ')) lb += ch;      // single spaces
        s.text (6, 10, diskOk() ? lb.substr (0, 29) : "", White);
    }
    s.text (7, 2, "Drive", Yellow);  s.text (7, 10, "FDD:-FloppyDisk-", Cyan);
    if (diskOk())
    {
        s.cellFill (9, 0, 40, 1, Yellow); s.text (9, 2, "Volume", Blue); s.text (9, 22, "Perf", Blue); s.text (9, 27, "Patch", Blue); s.text (9, 33, "Part", Blue);
        s.text (9, 37, "Smp", Black);
        int r = 10;
        for (const auto& v : floppy.volumes)
        {
            if (r > 20) break;
            s.text (r, 2, v.id + ":" + v.name, White);
            s.field (r, 21, 4, std::to_string (v.nPerf), White, -1, Align::Right);
            s.field (r, 27, 4, std::to_string (v.nPatch), White, -1, Align::Right);
            s.field (r, 32, 4, std::to_string (v.nPartial), White, -1, Align::Right);
            s.field (r, 37, 3, std::to_string (v.nSample), White, -1, Align::Right);
            ++r;
        }
    }
    else s.text (9, 2, "Open: choose an .IMG or .OUT file", Cyan);
    if (! imgMsg.empty()) s.text (21, 2, imgMsg, imgMsgErr ? Red : Cyan);
    drawKeys (s, { "Open", "SaveImg", "Eject", "---", "DiskLd" });
}


// ---- Load Wave: not a page of the real S-760 - the emulator's import of audio files, like the S-550 "DISK-Load Wave" (user 16.12.)
// the file becomes sample(s) + a partial + a patch on all keys (user 16:10); a stereo file a -L / -R pair (named like the Sampling page)
void Ui::setWave (bool ok, const std::string& name, std::vector<std::vector<float>> ch, double rate)
{
    if (! ok || ch.empty() || ch[0].size() < 16) { wvMsg = ok ? "Empty file" : name; wvMsgErr = true; return; }
    if (ch.size() > 2) ch.resize (2);
    wvCh = std::move (ch); wvRate = rate > 1000 ? rate : 44100; wvFile = name;
    std::string n = name; const auto sl = n.find_last_of ("/\\"); if (sl != std::string::npos) n.erase (0, sl + 1);
    const auto dot = n.rfind ('.'); if (dot != std::string::npos && dot > 0) n.erase (dot);
    for (auto& c : n) if ((unsigned char) c < 32 || (unsigned char) c > 126) c = '_'; else if (c == '_') c = ' ';
    wvName = n.substr (0, 16); while (! wvName.empty() && wvName.back() == ' ') wvName.pop_back();
    if (wvName.empty()) wvName = "NEW:Unnamed";
    wvPartName = wvPatchName = wvName;                                         // own names, default the sample name
    wvStereo = wvCh.size() == 2;
    wvMsg.clear(); wvMsgErr = false;
}

int Ui::wvRowAt (int x, int y) const
{
    if (pageId != "LoadWave") return -1;
    if (y >= 5 * kCellH && y < 6 * kCellH && x >= 17 * kCellW && x < 32 * kCellW) return 5;          // File [------] : file dialog
    if (x < 17 * kCellW || x >= 33 * kCellW || wvCh.empty()) return -1;
    const int r = y / kCellH;
    if (r >= 8 && r <= 15) return r;
    if ((r == 19 && wvMkPartial) || (r == 20 && wvMkPatch)) return r;                          // Partial Name / Patch Name
    return -1;                                                         // without a file the fields are only dashes
}

Ui::WvPlan Ui::wvPlan() const
{
    WvPlan p;
    if (wvCh.empty()) return p;
    p.nch = (wvStereo && wvCh.size() == 2) ? 2 : 1;
    const double tr = wvFreq == 0 ? 44100.0 : 22050.0;
    p.words = (long) std::floor ((double) wvCh[0].size() * tr / wvRate);
    const auto* v = (memLoaded || (floppy.ok && ! floppy.volumes.empty())) ? &mem() : nullptr;
    int slot = freeSlotIdx();
    if (p.nch == 2 && v) while (slot < 510 && (slotFilled (slot) || slotFilled (slot + 1))) ++slot;      // stereo: two free places side by side
    p.slot = std::min (slot, p.nch == 2 ? 510 : 511);
    p.partial = v ? (int) v->partials.size() : 0; p.patch = v ? (int) v->patchKey.size() : 0;
    p.need = (double) p.words * p.nch / 44100.0; p.free = freeSec();
    return p;
}

static std::vector<float> wvResample (const std::vector<float>& in, double ri, double ro)       // windowed sinc, cutoff below the lower Nyquist
{
    if (std::fabs (ri - ro) < 0.5) return in;
    const double step = ri / ro, fc = std::min (1.0, ro / ri) * 0.95; const int taps = 16;
    const size_t n = (size_t) std::floor ((double) in.size() / step);
    std::vector<float> o (n);
    for (size_t i = 0; i < n; ++i)
    {
        const double c = (double) i * step; const long k0 = (long) std::floor (c);
        double acc = 0, wsum = 0;
        for (long k = k0 - taps + 1; k <= k0 + taps; ++k)
        {
            const double t = (double) k - c; const double a = 3.14159265358979 * t * fc;
            const double sinc = std::fabs (a) < 1e-9 ? 1.0 : std::sin (a) / a;
            const double w = 0.5 + 0.5 * std::cos (3.14159265358979 * t / (taps + 1));
            const double g = sinc * w * fc; wsum += g;
            if (k >= 0 && k < (long) in.size()) acc += g * in[(size_t) k];
        }
        o[i] = (float) (wsum > 1e-9 ? acc / wsum : acc);
    }
    return o;
}

void Ui::wvImport()
{
    if (wvCh.empty()) { wvMsg = "Open a file first"; wvMsgErr = true; return; }
    ensureMem();
    auto& v = mem();
    const WvPlan pl = wvPlan();
    const int nch = pl.nch; const int t0 = pl.slot;
    const double tr = wvFreq == 0 ? 44100.0 : 22050.0;
    std::vector<float> o[2];
    if (nch == 2) { o[0] = wvResample (wvCh[0], wvRate, tr); o[1] = wvResample (wvCh[1], wvRate, tr); }
    else
    {
        std::vector<float> m = wvCh[0];
        if (wvCh.size() == 2) for (size_t i = 0; i < m.size() && i < wvCh[1].size(); ++i) m[i] = 0.5f * (m[i] + wvCh[1][i]);
        o[0] = wvResample (m, wvRate, tr);
    }
    double peak = 0; for (int c = 0; c < nch; ++c) for (float x : o[c]) peak = std::max (peak, (double) std::fabs (x));
    const float g = (wvNorm && peak > 1e-6) ? (float) (0.99997 / peak) : 1.0f;
    size_t n = o[0].size(); if (nch == 2) n = std::min (n, o[1].size());
    double reclaim = 0; for (int c = 0; c < nch; ++c) if (slotFilled (t0 + c)) reclaim += (double) v.samples[(size_t) (t0 + c)].pcm.size() / 44100.0;
    const size_t fit = (size_t) std::max (0.0, std::floor ((freeSec() + reclaim) * 44100.0 / nch + 1e-6));
    if (n > fit) { wvMsg = fit < 16 ? "Memory Full" : "Memory Full - file too long"; wvMsgErr = true; return; }       // like Sampling: nothing is cut silently
    std::string base = wvName.empty() ? std::string ("NEW:Unnamed") : wvName;
    if (nch == 2) { base = base.substr (0, 14); base.resize (14, ' '); }
    static const int fcode[2] = { 1, 3 };                                    // frequency code 44.1 / 22.05 kHz (kSmpFcode)
    for (int c = 0; c < nch; ++c)
    {
        DiskVolume::Smp sm;
        sm.name = nch == 1 ? base.substr (0, 16) : base + (c == 0 ? "-L" : "-R");
        sm.sec = (double) n / tr; sm.key = wvKey; sm.fcode = fcode[wvFreq ? 1 : 0]; sm.loopMode = wvLoop;
        const int nb = (int) ((n + (size_t) kBlockWords - 1) / (size_t) kBlockWords);
        sm.blocks = nb; sm.words = (long) n; sm.pcm.resize (n);
        for (size_t i = 0; i < n; ++i) sm.pcm[i] = (int16_t) std::max (-32768.0f, std::min (32767.0f, std::round (o[c][i] * g * 32767.0f)));
        sm.susS = 0; sm.susE = sm.loopEndW = (long) n - 1; sm.relS = 0; sm.relE = -1;          // loop over the whole sample (used when Loop Mode is not OneShot)
        sm.startBlock = (int) (v.mem.size() / (size_t) kBlockWords); sm.haveBlocks = nb; sm.complete = true;
        v.have.resize ((size_t) sm.startBlock, 0);
        v.mem.insert (v.mem.end(), sm.pcm.begin(), sm.pcm.end()); v.mem.resize ((size_t) (sm.startBlock + nb) * (size_t) kBlockWords, 0);
        v.have.insert (v.have.end(), (size_t) nb, 1);
        const int slot = t0 + c;
        if ((int) v.samples.size() <= slot) v.samples.resize ((size_t) slot + 1);
        else if (slotFilled (slot)) { const double oldSec = (double) v.samples[(size_t) slot].pcm.size() / 44100.0; v.usedSec = std::max (0.0, v.usedSec - oldSec); if (memLoaded) ldIntSec += oldSec; v.nSample--; }
        v.samples[(size_t) slot] = std::move (sm);
        v.nSample++; v.usedSec += (double) n / 44100.0; if (memLoaded) ldIntSec = std::max (0.0, ldIntSec - (double) n / 44100.0);
    }
    if (! wvMkPartial) { if (onSound) onSound (std::make_shared<const DiskVolume> (v)); wvMsg.clear(); wvMsgErr = false; wvDone = true; wvDoneMs = 0; return; }   // samples only
    std::string pn = wvPartName.empty() ? std::string ("NEW:Unnamed") : wvPartName; pn = pn.substr (0, 16); pn.resize (16, ' ');
    DiskVolume::Partial pa; pa.name = pn; pa.smp[0] = t0;
    if (nch == 2) { pa.smp[1] = t0 + 1; pa.slotPan[0] = -32; pa.slotPan[1] = 32; }          // as Quick Sampling
    v.partials.push_back (pa); v.nPartial = (int) v.partials.size();
    const int pi = (int) v.partials.size() - 1;
    curPartial = pi;
    if (! wvMkPatch) { if (onSound) onSound (std::make_shared<const DiskVolume> (v)); wvMsg.clear(); wvMsgErr = false; wvDone = true; wvDoneMs = 0; return; }
    std::array<int16_t, 88> km; km.fill ((int16_t) pi);                                       // patch: the partial on all keys
    v.patchKey.push_back (km); { std::string tn = wvPatchName.empty() ? std::string ("NEW:Unnamed") : wvPatchName; tn = tn.substr (0, 16); tn.resize (16, ' '); v.patchNames.push_back (tn); } v.patchPc.push_back ((int) v.patchKey.size() - 1); v.patchInfo.push_back (DiskVolume::PatchInfo());
    v.nPatch = (int) v.patchKey.size();
    curPartial = pi; curPatch = (int) v.patchKey.size() - 1;
    if (onSound) onSound (std::make_shared<const DiskVolume> (v));
    wvMsg.clear(); wvMsgErr = false; wvDone = true; wvDoneMs = 0;
}

bool Ui::wvClick (int x, int y, int dir)
{
    if (wvAsk)                                                                   // Confirmation as Load: Yes = clear the memory first, No = add, Cancel
    {
        const int b = dir > 0 ? 0 : ldButton (x, y);
        if (b == 0) return true;
        wvAsk = false;
        if (b == 3) return true;
        if (b == 1) { memVol = DiskVolume(); memVol.hasMap = false; memLoaded = true; ldIntSec = 363.8; perfX.clear(); curPartial = curPatch = 0; }
        wvImport();
        if (b == 1 && onMemStore) onMemStore();
        return true;
    }
    const int k = keyAt (x, y);
    if (dir <= 0 && k == 0) { if (onOpenWave) onOpenWave(); else { wvMsg = "Not available here"; wvMsgErr = true; } return true; }
    if (dir <= 0 && k == 2) { if (wvCh.empty()) { wvMsg = "Open a file first"; wvMsgErr = true; } else { wvMsg.clear(); wvAsk = true; } return true; }
    const int r = wvRowAt (x, y);
    if (r < 0 || dir == 0) return false;
    if (r == 5) { if (dir < 0) { if (onOpenWave) onOpenWave(); else { wvMsg = "Not available here"; wvMsgErr = true; } } return true; }
    const int d = dir < 0 ? -1 : 1;
    if (r == 19 || r == 20) { if (dir < 0) { patNameIdx = r == 19 ? 9101 : 9102; asciiBuf = r == 19 ? wvPartName : wvPatchName; asciiOw = true; asciiCur = std::min (15, (int) asciiBuf.size()); ascii = true; } return true; }
    if (r == 8) { if (dir < 0) { patNameIdx = 9100; asciiBuf = wvName; asciiOw = true; asciiCur = std::min (15, (int) asciiBuf.size()); ascii = true; } return true; }
    if (r == 9) wvFreq = wvFreq ? 0 : 1;
    else if (r == 10) wvKey = std::max (21, std::min (108, wvKey + d));
    else if (r == 11) { if (wvCh.size() == 2) wvStereo = ! wvStereo; }
    else if (r == 12) wvNorm = ! wvNorm;
    else if (r == 13) wvLoop = (wvLoop + 7 + d) % 7;
    else if (r == 14) { wvMkPartial = ! wvMkPartial; if (! wvMkPartial) wvMkPatch = false; }      // a patch needs the partial (GUESS)
    else if (r == 15) { wvMkPatch = ! wvMkPatch; if (wvMkPatch) wvMkPartial = true; }
    return true;
}

void Ui::drawLoadWave (Screen& s) const
{
    const int hr = overlay == Overlay::None && ! ascii ? wvRowAt (mx, my) : -1;
    auto row = [&] (int r, const char* l, const std::string& v, bool live) {
        s.text (r, 2, l, Yellow);
        if (live && hr == r) s.cellFill (r, 17, 16, 1, White);
        s.text (r, 17, v.substr (0, 16), live && hr == r ? Blue : live ? White : Cyan); };          // mouse-over: blue on white (user 17.12.)
    const bool have = ! wvCh.empty();
    std::string fn = wvFile; { const auto sl = fn.find_last_of ("/\\"); if (sl != std::string::npos) fn.erase (0, sl + 1); }
    s.text (5, 2, "File", Yellow);
    {
        std::string f = have ? fn.substr (0, 15) : std::string (15, '-'); f.resize (15, ' ');
        const bool h = hr == 5;
        s.text (5, 16, "[", Cyan); if (h) s.cellFill (5, 17, 15, 1, White);
        s.text (5, 17, f, h ? Blue : have ? White : Cyan); s.text (5, 32, "]", Cyan);
    }
    if (have)
    {
        char b[48]; std::snprintf (b, sizeof b, "%.1fkHz %s %.1fs", wvRate / 1000.0, wvCh.size() == 2 ? "St" : "Mono", (double) wvCh[0].size() / wvRate);
        s.text (6, 2, "Format", Yellow); s.text (6, 17, b, Cyan);
    }
    row (8,  "Name",      have ? wvName : "---", have);
    row (9,  "Freq",      ! have ? "---" : wvFreq ? "22.05kHz" : "44.1kHz", have);
    row (10, "Orig Key",  have ? noteName (wvKey) + " (" + std::to_string (wvKey) + ")" : "---", have);
    row (11, "Channel",   ! have ? "---" : (wvStereo && wvCh.size() == 2) ? "Stereo" : "Mono", have);
    row (12, "Normalize", have ? (wvNorm ? "On" : "Off") : "---", have);
    row (13, "Loop Mode", have ? kLoopModes[std::max (0, std::min (6, wvLoop))] : "---", have);
    row (14, "Create Partial", have ? (wvMkPartial ? "Yes" : "No") : "---", have);
    row (15, "Create Patch",   have ? (wvMkPatch ? "Yes" : "No") : "---", have);
    if (have)
    {
        const WvPlan p = wvPlan();
        auto num = [] (int i) { char b[8]; std::snprintf (b, sizeof b, "%03d", i + 1); return std::string (b); };
        std::string nm = wvName.substr (0, p.nch == 2 ? 14 : 16);
        s.text (17, 2, "Sample", Yellow);  if (p.nch == 2) nm.resize (14, ' ');
        s.text (17, 17, nm + (p.nch == 2 ? "-L" : ""), White);
        if (p.nch == 2) s.text (18, 17, nm + "-R", White);
        row (19, "Partial Name", wvMkPartial ? wvPartName : "---", wvMkPartial);
        row (20, "Patch Name",   wvMkPatch ? wvPatchName : "---", wvMkPatch);
        char b[48]; std::snprintf (b, sizeof b, "%.1fs / Free %.1fs", p.need, p.free);
        s.text (21, 2, "Memory", Yellow);  s.text (21, 17, b, p.need > p.free ? Red : White);
    }
    if (! wvMsg.empty()) s.text (22, 2, wvMsg.substr (0, 38), wvMsgErr ? Red : Cyan);
    drawKeys (s, { "Open", "---", "Load", "---", "---" });
    if (wvDone) { s.textPx (26, 16, "!!", Yellow, 8); s.text (2, 3, "Complete", Yellow); }      // as Copy (photo): yellow in the black row
    if (wvAsk) { s.text (4, 1, "Load....", Cyan); drawLoadDialog (s); }
}

void Ui::drawDiskLoad (Screen& s) const
{
    const bool cdHover = onDiskCd (mx, my) && overlay == Overlay::None;
    const bool util = pageId == "DiskUtility";                                     // Disk Utility: the same body without the marks (photo)
    const bool has = diskCd >= 0;
    const auto dl = driveList();
    const Drv* dr = has ? &dl[(size_t) diskCd] : nullptr;
    const bool row5 = ! util && overlay == Overlay::None && ldSt == LdSt::Idle && my >= 5 * kCellH && my < 6 * kCellH;
    tgIdField (s, 1, "TG", kTgCode[tgSel], row5 && mx >= 16 && mx < 144); tgIdField (s, 11, "ID", idSel.empty() ? std::string ("All") : idSel, row5 && mx >= 176 && mx < 288); s.text (5, 20, "CD[", Yellow);
    if (cdHover) s.cellFill (5, 23, 16, 1, White);
    s.text (5, 23, has ? dr->label : "-1:No Drive     ", cdHover ? Blue : White); s.text (5, 39, "]", Yellow);
    const int n = has ? (int) dr->files.size() : 0, total = has ? dr->total : 0;
    s.cellFill (7, 0, 30, 1, Yellow); s.field (7, 1, 8, std::to_string (total) + "files", Blue, -1, Align::Right); s.text (7, 23, "Time", Blue); s.text (7, 28, "P#", Blue);
    const int hr = ! util && overlay == Overlay::None && ldSt == LdSt::Idle ? diskRowAt (mx, my) : -1;
    int marked = 0;
    if (ldSt == LdSt::Scan || ldSt == LdSt::Please || ldSt == LdSt::Working)
    {
        s.text (4, 1, "Load....", White); s.text (4, 9, ldVol, White);
        char b2[16]; std::snprintf (b2, sizeof b2, "%d/%4d", ldFile, (int) ldVols.size()); s.text (4, 33, b2, White);
        for (int i = 0; i < n; ++i) marked += (int) ((diskMarks >> i) & 1);
        const int from = std::max (0, (int) ldLog.size() - 16);
        for (int i = from; i < (int) ldLog.size(); ++i)
        {
            const int r = 8 + i - from; const std::string& t = ldLog[(size_t) i];
            if (! t.empty() && t[0] == '#') s.text (r, 0, t, Yellow); else s.text (r, 3, t, White);
        }
    }
    else
    for (int i = 0; i < n; ++i) marked += (int) ((diskMarks >> i) & 1);
    if (ldSt == LdSt::Idle || ldDialog())
    for (int i = diskTop; i < n && i < diskTop + 16; ++i)
    {
        const int r = 8 + i - diskTop;
        const bool hov = i == hr, mk = (diskMarks >> i) & 1;
        s.field (r, 2, 2, std::to_string (i + 1), White, -1, Align::Right);      // file number: plain digits
        s.textPx (64, r * kCellH, ":", White);                                          // colon after the number (user 19.12.; was a dotted double bar)
        if (mk) s.text (r, 5, "\x90", White);
        if (hov) s.cellFill (r, 6, 16, 1, White);
        const Col c = hov ? Blue : White;
        s.text (r, 6, dr->files[(size_t) i].id.empty() ? dr->files[(size_t) i].name : dr->files[(size_t) i].id + ":" + dr->files[(size_t) i].name, c);
        s.field (r, 22, 5, dr->files[(size_t) i].time, White, -1, Align::Right);      // right edge col 26 as before; 3-digit seconds ("142,3") fit
        s.text (r, 28, "--", White);
    }
    char buf[32];
    s.cellFill (7, 31, 9, 1, Yellow); s.field (7, 31, 9, "Int.", Blue, -1, Align::Center);
    { std::snprintf (buf, sizeof buf, "%.1f", std::max (0.0, ldIntSec)); for (char* q = buf; *q; ++q) if (*q == '.') *q = ',';
      s.field (8, 31, 9, splitDemo ? "330,4sec" : std::string (buf) + "sec", Cyan, -1, Align::Right); }
    s.cellFill (9, 31, 9, 1, Yellow); s.field (9, 31, 9, "Disk", Blue, -1, Align::Center);
    std::snprintf (buf, sizeof buf, "%.1f", has ? dr->freeSec : 0.0);
    for (char* q = buf; *q; ++q) if (*q == '.') *q = ',';
    s.field (10, 31, 9, std::string (buf) + "sec", Cyan, -1, Align::Right);
    if (! util) { s.cellFill (11, 31, 9, 1, Yellow); s.field (11, 31, 9, "Marked", Blue, -1, Align::Center); s.field (12, 31, 9, std::to_string (marked), Cyan, -1, Align::Right); }
    if (util) drawKeys (s, { "ParkHds", "Restart", "Format", "---", "VolInfo" });
    else drawKeys (s, { "\001AllOn", "---", "Load", sys.overwrite ? "\001OW On" : "\001OW Off", "VolInfo" });
    if (ldDialog()) s.text (4, 1, "Load....", Cyan);
    if (imgMsgErr && ! imgMsg.empty() && ldSt == LdSt::Idle) s.text (21, 2, imgMsg, Red);
    if (! util && ldSt == LdSt::Idle && overlay == Overlay::None && keyAt (mx, my) == 2) { s.cellFill (24, 16, 7, 1, Black); s.text (24, 16, "Load", White); }     // key under the pointer: black
    drawLoadDialog (s);
}

int Ui::splitPartOf (int n) const
{
    if (! patchHave() || n < 21 || n > 108) return -1;
    const auto& v = mem(); const size_t pi = (size_t) std::max (0, std::min ((int) v.patchInfo.size() - 1, curPatch));
    return pi < v.patchKey.size() ? (int) v.patchKey[pi][(size_t) (n - 21)] : -1;
}

void Ui::splitSync() const                                         // loads the split area of the selected note (after a change of the note or the patch)
{
    if (! patchHave()) return;
    const int key = curPatch * 1000 + curNote;
    if (key == splFor) return;
    splFor = key;
    const int note = std::max (21, std::min (108, curNote)), cur = splitPartOf (note);
    splLo = splHi = note;
    while (splLo > 21 && splitPartOf (splLo - 1) == cur) --splLo;
    while (splHi < 108 && splitPartOf (splHi + 1) == cur) ++splHi;
    splPart = cur + 1;
    const auto& v = mem(); const size_t pi = (size_t) std::max (0, std::min ((int) v.patchInfo.size() - 1, curPatch));
    splType = v.patchInfo[pi].type[note - 21];
}

void Ui::splitSet (int lo, int hi)                                   // F3 Set / SetOff: the selected partial (or Off) is split to the keys lo..hi
{
    if (! patchHave()) return;
    auto& v = mem(); const size_t pi = (size_t) std::max (0, std::min ((int) v.patchInfo.size() - 1, curPatch));
    if (pi >= v.patchKey.size()) return;
    const int pa = splPart - 1;
    if (splMode == 2 && pa >= 0) for (auto& e : v.patchKey[pi]) if (e == pa) e = -1;            // Move: the old area of the partial is given up
    for (int n = std::max (21, lo); n <= std::min (108, hi); ++n)
    {
        v.patchKey[pi][(size_t) (n - 21)] = (int16_t) pa;
        v.patchInfo[pi].type[n - 21] = (uint8_t) splType;
    }
    splFor = -1; splitSync();
    if (onSound) onSound (std::make_shared<const DiskVolume> (mem()));
}

// range bar of Patch Split: yellow = the ranges of the partials, white = no partial, red = range of the selected note
void Ui::drawSplitBar (Screen& s) const
{
    const bool have = patchHave();
    const DiskVolume* v = have ? &mem() : nullptr;
    const int pi = have ? std::max (0, std::min ((int) v->patchInfo.size() - 1, curPatch)) : 0;
    const int note = std::max (21, std::min (108, curNote));
    const bool keysOk = have && (size_t) pi < v->patchKey.size();
    auto partOf = [&] (int n) { return keysOk ? (int) v->patchKey[(size_t) pi][(size_t) (n - 21)] : -1; };
    const int cur = partOf (note);
    int lo = note, hi = note;
    while (lo > 21 && partOf (lo - 1) == cur) --lo;
    while (hi < 108 && partOf (hi + 1) == cur) ++hi;
    if (! have) { lo = 21; hi = 108; }
    // keyboard with the split ranges (x = 112 + (note - 21) * 416 / 88)
    auto px = [] (int n) { return 112 + (int) ((n - 21) * 416.0 / 88.0); };
    // range bar: yellow = the ranges of the partials (black gap between two), white = no partial, red = the range of the selected note
    if (! keysOk) s.fill (112, 150, 414, 3, Red);
    else
    {
        for (int n = 21; n <= 108;)
        {
            int e = n; while (e < 108 && partOf (e + 1) == partOf (n)) ++e;
            const int x0 = px (n), x1 = e == 108 ? 526 : px (e + 1);
            s.fill (x0, 150, x1 - x0, 3, n >= lo && e <= hi ? Red : partOf (n) < 0 ? White : Yellow);
            if (n > 21) s.fill (x0, 150, 2, 3, Black);
            n = e + 1;
        }
    }
    if (have) { splitSync(); }
    const int bl = have ? splLo : lo, bh = have ? splHi : hi;
    const int bx0 = px (bl), bx1 = bh == 108 ? 526 : px (bh + 1);   // bracket (pending L.P / U.P) above the selected range, tick marks at both ends
    s.fill (bx0, 147, bx1 - bx0, 1, Cyan);
    s.fill (bx0, 146, 2, 3, Cyan); s.fill (bx1 - 2, 146, 2, 3, Cyan);
    s.fill (px (note) - 1, 156, 8, 2, Cyan);                       // marker under the key of the current note
}

// Patch Split (screenshot of the real S-760).  Empty state = no volume loaded; demo state = the loaded patch of the second screenshot.
void Ui::drawPatchSplit (Screen& s) const
{
    const bool have = patchHave();
    const DiskVolume* v = have ? &mem() : nullptr;
    const int pi = have ? std::max (0, std::min ((int) v->patchInfo.size() - 1, curPatch)) : 0;
    const int note = std::max (21, std::min (108, curNote));
    const bool keysOk = have && (size_t) pi < v->patchKey.size();
    (void) keysOk; (void) pi;
    if (have) { splitSync(); drawPatchHead (s); }
    else
    {
        s.text (4, 0, "\004[  1]", Cyan); s.text (4, 6, "-", White); s.text (4, 9, ":", White); s.text (4, 21, "1", White);
        s.text (5, 1, "Used:", Cyan); s.text (5, 9, "0,0sec", Cyan); s.text (5, 15, "PG#:", Yellow); s.text (5, 21, "1", White);
    }
    s.cellFill (6, 0, 40, 1, Yellow);
    s.text (6, 1, "Note#", Blue); s.text (6, 10, "Partial Name", Blue); s.text (6, 26, "L.P", Blue); s.text (6, 30, "U.P", Blue); s.text (6, 35, "Type", Blue);
    const int f = have ? envFieldAt (mx, my) : -1;
    auto fld = [&] (int id, int col, int w, const std::string& txt, bool right)       // field of row 7; inverted while the pointer is on it
    {
        const bool h = f == id;
        if (h) s.cellFill (7, col, w, 1, White);
        if (right) s.field (7, col, w, txt, h ? Blue : White, -1, Align::Right); else s.text (7, col, txt, h ? Blue : White);     // user 14.12. 11:22: hover = white bar, blue text (as every other S-760 field)
    };
    {
        const bool h = f == 40;
        if (h) s.cellFill (7, 0, 6, 1, White);
        s.text (7, 0, "\004", h ? Blue : Cyan); s.text (7, 1, "[" + noteName (note) + "]", h ? Blue : White);
    }
    const int pn = have ? splPart - 1 : -1;
    const DiskVolume::Partial* pa = pn >= 0 && have && pn < (int) v->partials.size() ? &v->partials[(size_t) pn] : nullptr;
    if (pa) { fld (41, 6, 19, "", false); sampleNo (s, 7, 6, 3, pn + 1, f == 41 ? Blue : White); s.text (7, 9, pa->name, f == 41 ? Blue : White); }      // capture 14.12. 11:16: small partial number (like the sample rows), name from col 9; the bar covers number + name
    else { fld (41, 6, 19, "", false); s.text (7, 6, "--", f == 41 ? Blue : White); s.text (7, 9, "------Off-------", f == 41 ? Blue : White); }
    fld (42, 26, 3, noteName (have ? splLo : 21), false); fld (43, 30, 3, noteName (have ? splHi : 108), false);
    { const int ty = have ? splType : 0; fld (44, 35, 5, ty == 0 ? "Poly" : ty == 1 ? "Mono" : "Exc" + std::to_string (ty - 1), false); }
    s.cellFill (10, 1, 37, 1, Cyan);
    s.text (10, 10, "Sample Name", Blue); s.text (10, 29, "Time", Blue); s.text (10, 34, "Key", Blue);
    for (int i = 0; i < 4; ++i)
    {
        const int r = 11 + i;
        s.text (r, 2, "[" + std::to_string (i + 1) + "]", Cyan);
        const int q = pa ? pa->smp[i] : -1;
        if (q >= 0 && q < (int) v->samples.size())
        {
            const auto& sm = v->samples[(size_t) q];
            sampleNo (s, r, 6, 3, q + 1, Cyan); s.text (r, 9, sm.name, Cyan);
            s.field (r, 27, 6, timeStr (sm.sec) + "sec", Cyan, -1, Align::Right); s.text (r, 34, noteName (sm.key), Cyan);      // capture 11:16: time ends col 32, a blank before the key (col 34)
        }
        else
        {
            s.text (r, 6, "--", Cyan); s.text (r, 9, "------Off-------", Cyan);
            s.field (r, 29, 4, "-sec", Cyan, -1, Align::Right); s.text (r, 36, "-", Cyan);
        }
    }
    drawKeyboard (s);                                              // keyboard with hover frame, key marker and label; the range bar is drawn by drawSplitBar
    static const char* mi[3] = { "\001MIDISel", "\001MIDISet", "\001MIDIOff" }, *mo[3] = { "\0011Key", "\001 O.W", "\001Move" };
    drawKeys (s, { mi[splMidi % 3], mo[splMode % 3], have && splPart == 0 ? "SetOff" : "Set", "---", "---" });
}

static void blankCells (Screen& s, int x, int y, int w, int h);

void Ui::drawMenu (Screen& s) const
{
    int x, y, w, h;
    if (! menuRect (x, y, w, h)) return;
    if (overlay == Overlay::Init) { drawInit (s); return; }
    if (overlay == Overlay::Cmd) { drawCmd (s); return; }
    if (overlay == Overlay::VolInfo)                                // Volume Information (VolInfo key): contents of the internal memory (screenshot of the real S-760)
    {
        blankCells (s, x, y, w, h);
        s.fill (x + 8, y + 4, w, h, Black);
        s.fill (x, y, w, h, Black); s.fill (x + 2, y + 1, w - 4, h - 2, White); s.fill (x + 6, y + 3, w - 12, h - 6, Black); s.fill (x + 8, y + 4, w - 16, h - 8, Blue);
        s.fill (x + 8, 9 * kCellH, w - 16, kCellH, Cyan); s.text (9, 4, "Volume Information", Black);
        const auto& v = mem(); const bool have = partOk();
        s.text (11, 4, "Files", Yellow); s.text (11, 22, "Wave Memory", Yellow);
        static const char* lab[4] = { "Performance", "Patch", "Partial", "Sample" };
        const int val[4] = { have ? v.nPerf : 0, have ? v.nPatch : 0, have ? v.nPartial : 0, have ? v.nSample : 0 };
        for (int i = 0; i < 4; ++i) { s.text (12 + i, 4, lab[i], Cyan); s.field (12 + i, 14, 5, std::to_string (val[i]), Cyan, -1, Align::Right); }
        char b[32]; const double fr = memLoaded ? ldIntSec : std::max (0.0, 363.8 - (have ? v.usedSec : 0.0));
        std::snprintf (b, sizeof b, "%.1f", fr); for (char* q = b; *q; ++q) if (*q == '.') *q = ',';
        s.text (12, 22, "Total:", Cyan); s.field (12, 28, 8, "32Mbyte", Cyan, -1, Align::Right);
        s.field (13, 28, 8, "363,8sec", Cyan, -1, Align::Right);
        s.text (15, 22, "Free :", Cyan); s.field (15, 28, 8, std::string (b) + "sec", Cyan, -1, Align::Right);
        return;
    }
    if (overlay == Overlay::PartMap)                                // Part Map (F4 PartMap on Perform Play 1): photo of the real S-760
    {
        blankCells (s, x, y, w, h);
        s.fill (x + 8, y + 4, w, h, Black);
        s.fill (x, y, w, h, Black); s.fill (x + 2, y + 1, w - 4, h - 2, White); s.fill (x + 6, y + 3, w - 12, h - 6, Black); s.fill (x + 8, y + 4, w - 16, h - 8, Blue);
        s.fill (x + 8, 8 * kCellH, w - 16, kCellH, Cyan); s.text (8, 5, "Part Map", Black);
        s.text (9, 5, "Perform", Yellow);
        { const int pn = playCount() > 0 ? curPerf + 1 : 1; const std::string nm = playCount() > 0 ? mem().perfNames[(size_t) std::min ((int) mem().perfNames.size() - 1, curPerf)].substr (0, 16) : "";
          s.text (9, 15, std::string ("[") + (pn < 10 ? " " : "") + std::to_string (pn) + "]" + nm, White); }
        s.text (11, 5, "Parameter", Yellow); s.text (11, 15, "[", White); s.text (11, 19, "Program Number", White); s.text (11, 34, "]", White);
        const int hp = pmPartAt (mx, my);                                                        // the part under the pointer: number and patch name
        { std::string nm = hp >= 0 && hp < 16 && ! playName (hp).empty() ? playName (hp).substr (0, 16) : std::string (hp >= 0 ? "------Off-------" : "----------------");
          nm.resize (16, ' ');
          const std::string pn = hp < 0 ? "--" : std::string (hp < 9 ? " " : "") + std::to_string (hp + 1);
          s.text (12, 7, "Part(" + pn + ")[" + nm + "]", Cyan); }
        for (int p = 0; p < 32; ++p)
        {
            const int b = p / 8, r = 13 + p % 8, c0 = 4 + 8 * b;
            s.field (r, c0, 2, std::to_string (p + 1), Yellow, -1, Align::Right);
            s.text (r, c0 + 2, ":", Yellow);
            const bool has = p < 16 && playCount() > 0 && part[p].patch >= 0;                  // program number = patch number of the part (guessed)
            const bool hv = hoverIdx == p;                                                       // hover: the 4 cells white, text blue (photo)
            if (hv) s.cellFill (r, c0 + 3, 4, 1, White);
            s.field (r, c0 + 3, 4, has ? std::to_string (part[p].patch + 1) : "----", hv ? Blue : White, -1, Align::Right);
        }
        return;
    }
    if (overlay == Overlay::SoloMute)                               // Solo/Mute (F3 Sol/Mut on Perform Play 1): photo of the real S-760
    {
        blankCells (s, x, y, w, h);
        s.fill (x + 8, y + 4, w, h, Black);
        s.fill (x, y, w, h, Black); s.fill (x + 2, y + 1, w - 4, h - 2, White); s.fill (x + 6, y + 3, w - 12, h - 6, Black); s.fill (x + 8, y + 4, w - 16, h - 8, Blue);
        s.fill (x + 8, 8 * kCellH, w - 16, kCellH, Cyan); s.text (8, 5, "Solo/Mute", Black);
        s.text (9, 5, "Perform", Yellow);
        { const int pn = playCount() > 0 ? curPerf + 1 : 1; const std::string nm = playCount() > 0 ? mem().perfNames[(size_t) std::min ((int) mem().perfNames.size() - 1, curPerf)].substr (0, 16) : "";
          s.text (9, 15, std::string ("[") + (pn < 10 ? " " : "") + std::to_string (pn) + "]" + nm, White); }
        const int hp = hoverIdx >= 0 && hoverIdx < 64 ? hoverIdx / 2 : -1;                       // the part under the pointer: its number and patch name (photo)
        { std::string nm = hp >= 0 && hp < 16 && ! playName (hp).empty() ? playName (hp).substr (0, 16) : std::string (hp >= 0 ? "------Off-------" : "----------------");
          nm.resize (16, ' ');
          const std::string pn = hp < 0 ? "--" : std::string (hp < 9 ? " " : "") + std::to_string (hp + 1);
          s.text (11, 7, "Part(" + pn + ")[" + nm + "]", Cyan); }
        for (int p = 0; p < 32; ++p)
        {
            const int b = p / 8, r = 12 + p % 8, c0 = 4 + 8 * b;
            s.field (r, c0, 2, std::to_string (p + 1), Yellow, -1, Align::Right);
            s.text (r, c0 + 2, ":", Yellow);
            for (int k = 0; k < 2; ++k)                                                          // S, M: switch (dot / square) + letter
            {
                const int cc = c0 + 3 + 2 * k, cx = cc * kCellW, it = 2 * p + k, y0 = r * kCellH;
                const bool on = k == 0 ? smSolo[p] : smMute[p], hv = hoverIdx == it;
                if (hv) s.cellFill (r, cc, 2, 1, White);                                          // hover: both cells inverted (photo)
                s.text (r, cc + 1, k == 0 ? "S" : "M", hv ? Blue : White);
                const Col c = hv ? Blue : on ? Red : White;
                if (on) { s.fill (cx + 2, y0 + 1, 12, 1, c); s.fill (cx + 2, y0 + 6, 12, 1, c); s.fill (cx + 2, y0 + 1, 2, 6, c); s.fill (cx + 12, y0 + 1, 2, 6, c); }    // ON: hollow square (red)
                else s.fill (cx + 6, y0 + 3, 4, 2, c);                                          // OFF: small dot
            }
        }
        for (int b = 0; b < 4; ++b)                                                              // All up
        {
            const bool hs = hoverIdx == 64 + b; const int bx = 122 + 128 * b;
            s.fill (bx, 165, 60, 14, Cyan); s.fill (bx + 2, 166, 56, 12, Blue); if (hs) s.fill (bx + 6, 168, 48, 8, Cyan);        // hover: Cyan block inside a Blue ring (photo)
            const Col tc = hs ? Blue : Cyan;                                                    // "All" + arrow: proportional, glyph by glyph (photo)
            s.textPx (bx + 4, 168, "A", tc, 16); s.textPx (bx + 16, 168, "l", tc, 16); s.textPx (bx + 24, 168, "l", tc, 16); s.textPx (bx + 38, 168, "\x92", tc, 16);
        }
        return;
    }
    s.fill (x + 8, y + 4, w, h, Black);                            // shadow (measured: 8 px right, 4 px down)
    if (overlay == Overlay::FileInfo)
    {
        s.fill (x, y, w, h, Black);                                 // frame as the pull-down menus, dithered interior
        s.fill (x + 2, y + 1, w - 4, h - 2, White);
        s.fill (x + 6, y + 3, w - 12, h - 6, Black);
        s.dither (x + 8, y + 4, w - 16, h - 8, Black, Blue);
        s.fill (x + 8, 4 * kCellH, w - 16, kCellH, Cyan);
        s.text (4, 9, "Disk File Info.", Black);
        int nv, np, nt;
        const auto lines = infoLines (infoFile, nv, np, nt);
        const auto dlist = driveList();
        const auto& f = dlist[(size_t) diskCd].files[(size_t) infoFile];
        s.text (5, 9, std::string ("[Volm]") + f.id + ":" + f.name, Yellow);
        for (int i = 0; i < 11; ++i)
        {
            const size_t k = (size_t) (infoTop + i);
            if (k >= lines.size()) break;
            s.text (6 + i, 9 + 3 * lines[k].indent, lines[k].text, Cyan);
        }
        s.text (17, 10, "Volume:", Magenta);      s.field (17, 22, 3, std::to_string (nv), Magenta, -1, Align::Right);
        s.text (18, 10, "Performance:", Magenta); s.field (18, 22, 3, std::to_string (np), Magenta, -1, Align::Right);
        s.text (19, 10, "Patch:", Magenta);       s.field (19, 22, 3, std::to_string (nt), Magenta, -1, Align::Right);
        const bool hv = onInfoArrows (mx, my);
        s.fill (441, 141, 60, 14, Cyan); s.dither (444, 142, 56, 12, Black, Blue);                       // frame (2 px sides), inside the window background
        if (hv) s.fill (447, 144, 48, 8, Cyan);                                                             // (same hover rule)
        s.text (18, 28, "\x94/\x92", hv ? Magenta : Cyan);
        if (hv) ditherText (s, 441, 141, 60, 14);
        return;
    }
    if (overlay == Overlay::SelectDrive)
    {
        blankCells (s, x, y, w, h);
        s.fill (x + 8, y + 4, w, h, Black);                         // photo 11.12. 14:53: black shadow 8 px right / 4 px below (like Select Target)
        s.fill (x, y, w, h, Black);                                 // frame as measured on the photo 14:53 (same as Select Sample): sides black 2 / cyan 4 / black 2 px, top + bottom black 1 / cyan 2 / black 1 px
        s.fill (x + 2, y + 1, w - 4, h - 2, Cyan);
        s.fill (x + 6, y + 3, w - 12, h - 6, Black);
        s.fill (x + 8, y + 4, w - 16, h - 8, Blue);
        s.fill (x + 8, 7 * kCellH, w - 16, kCellH, Green);
        s.text (7, 16, "Select Drive", Black);
        const auto av = availDrives();
        const auto dl = driveList();
        for (int i = 0; i < (int) av.size(); ++i)
        {
            const int r = 9 + i, dv = av[(size_t) i];
            const bool cur = dv == diskCd, hov = i == hoverIdx;
            Col col = cur ? Red : White;
            const Col bc = col;                                                              // "[-]" keeps its colour (photo 15.12. 10:05: HD5 hovered, bracket white)
            if (hov) { s.cellFill (r, 16, 16, 1, cur ? Red : White); col = Blue; }              // hover: blue on white (photo 15.12. 10:05), not black
            if (cur) s.text (r, 15, "\xc2", Red);                                           // photo 11:55: the bullet stays red beside the red bar
            s.text (r, 16, dl[(size_t) dv].label.substr (0, 16), col);
            const int cdN = cdDiscAt (-1, r * kCellH);                                       // six-disk changer: "[n]" = disk 1-6 of the CD-ROM drive (manual Adv. p.5-14), other drives "[-]"
            if (dv < 8)                                                                       // photo 15.12. 11:53: pointer on "[-]" = white frame around it, text unchanged, status Dec/Inc
            {
                const bool hb = brkAt (mx, my) == dv;                                          // photos 11:53 / 11:54 (enlarged): block over the 3 cells, white (current drive: red), text blue
                if (hb) s.cellFill (r, 32, 3, 1, cur ? Red : White);
                s.text (r, 32, cdN >= 0 ? "[" + std::to_string (cdN + 1) + "]" : std::string ("[-]"), hb ? Blue : bc);
            }
        }
        const bool hs = hoverIdx == 10;
        s.fill (346, 157, 75, 15, Cyan); s.fill (348, 158, 71, 13, Blue);                             // inner area 2 px in (the screen fills pairs of pixels: 1 px lost a side line, user 15.12. 10:32)
        if (hs) s.fill (352, 160, 63, 8, Cyan);                                                       // (same hover rule)
        s.text (20, 22, "Scan", hs ? Blue : Cyan);
        return;
    }
    if (overlay == Overlay::SelectTarget)
    {
        blankCells (s, x, y, w, h);
        s.fill (x + 8, y + 4, w, h, Black);                                                       // shadow
        s.fill (x, y, w, h, Black); s.fill (x + 2, y + 1, w - 4, h - 2, Cyan); s.fill (x + 6, y + 3, w - 12, h - 6, Black); s.fill (x + 8, y + 4, w - 16, h - 8, Blue);      // frame like Select Drive / Select Sample (Rule 4, no own photo)
        s.fill (x + 8, 7 * kCellH, w - 16, kCellH, Green);
        s.text (7, 4, "Select Target", Black);
        for (int i = 0; i < (pageId == "DiskSave" ? 5 : 8); ++i)
        {
            const int r = 9 + i; const bool cur = i == (pageId == "DiskSave" ? svTg : tgSel), hov = i == hoverIdx;
            Col col = cur ? Red : White;
            if (hov) { s.cellFill (r, 4, 17, 1, cur ? Red : White); col = Blue; }                    // as Select Drive (photo 15.12. 10:05): blue on white
            if (cur) s.text (r, 3, "\xc2", hov ? Blue : Red);
            s.text (r, 4, kTgName[i], col);
            s.text (r, 16, std::string ("[") + kTgCode[i] + "]", col);
        }
        return;
    }
    if (overlay == Overlay::SelectVolId)
    {
        blankCells (s, x, y, w, h);
        s.fill (x + 8, y + 4, w, h, Black);
        s.fill (x, y, w, h, Black); s.fill (x + 2, y + 1, w - 4, h - 2, White); s.fill (x + 6, y + 3, w - 12, h - 6, Black); s.fill (x + 8, y + 4, w - 16, h - 8, Blue);
        s.fill (x + 8, 5 * kCellH, w - 16, kCellH, Green);
        s.text (5, 8, "Select Volume ID", Black);
        const auto& ids = volIds();
        for (int i = 0; i < (int) ids.size(); ++i)
        {
            const int r = 7 + i / 5, c = 8 + 4 * (i % 5);
            const bool hov = i == hoverIdx, cur = ids[(size_t) i] == idSel;
            std::string t = ids[(size_t) i]; if (t[0] >= '0' && t[0] <= '9') while (t.size() < 3) t = " " + t;           // names left, numbers right (photo)
            if (hov) s.cellFill (r, c + 0, 3, 1, cur ? Red : White);
            s.text (r, c, t, hov ? Blue : cur ? Red : White);                                                   // hover blue (user 15.12. 11:46, all pull-downs)
        }
        const bool hv = hoverIdx == 110;
        s.fill (441, 53, 60, 14, Cyan);
        s.fill (443, 54, 56, 12, Blue); if (hv) s.fill (447, 56, 48, 8, Cyan);                             // side lines 2 px (closed frame); hover: block inside (same hover rule)
        s.text (7, 28, "\x94/\x92", hv ? Blue : Cyan);
        const char* const bl[3] = { "Sort", pageId == "DiskSave" ? "Thr" : "All", "Make" };          // Disk Save: F2 Thru keeps the Volume ID (manual Adv. 3-73; label GUESS)
        for (int b = 0; b < 3; ++b)
        {
            const bool hs = hoverIdx == 100 + b; const int bx = kIdBtn[b][0], bw = kIdBtn[b][1];
            s.fill (bx, 165, bw, 15, Cyan); s.fill (bx + 2, 166, bw - 4, 13, Blue);                   // inner area 2 px in: closed frame (user 15.12. 10:32)
            if (hs) s.fill (bx + 6, 168, bw - 12, 8, Cyan);                                             // (same hover rule)
            s.textPx (bx + (bw - (int) std::string (bl[b]).size() * kCellW) / 2, 168, bl[b], hs ? Blue : Cyan, kCellW);
        }
        return;
    }
    if (overlay == Overlay::Jump || overlay == Overlay::Mark)
    {
        const bool mk = overlay == Overlay::Mark;
        // frame measured on the photos 13:07 / 13:09 (as the pull-down menus, yellow instead of white): black 1 / yellow 2 / black 1 px (sides 2 / 4 / 2), title bar row 5, shadow 8 right / 4 below
        s.fill (x + 8, y + 4, w, h, Black);
        s.fill (x, y, w, h, Black); s.fill (x + 2, y + 1, w - 4, h - 2, Yellow); s.fill (x + 6, y + 3, w - 12, h - 6, Black);
        s.dither (x + 8, y + 4, w - 16, h - 8, Black, Blue);
        s.fill (x + 8, y + 4, w - 16, kCellH, Yellow);
        s.text (5, (x + 24) / 16, mk ? "Mark" : "Jump", Black);
        const int c0 = mk ? 5 : 10;                                                                // numbers col 10 (Mark 5), separator +2, "*" +3, name +4 (photos)
        for (size_t i = 0; i < jumpList.size(); ++i)
        {
            const int r = 7 + (int) i;
            const bool hov = (int) i == hoverIdx && markAsk < 0;
            char num[16]; std::snprintf (num, sizeof num, "%02d", (int) i + 1);
            if (hov) s.cellFill (r, c0 + 3, 19, 1, White);                                         // bar: from the "*" column, 19 cells (photos)
            s.text (r, c0, num, White);
            for (int k : { 0, 1, 3, 4, 6, 7 }) s.fill ((c0 + 2) * kCellW + 8, r * kCellH + k, 4, 1, White);   // dotted bar after the number (photos 13:07 / 13:09)
            const std::string& t = jumpList[i].first;
            if (! t.empty() && t[0] == '*') s.text (r, c0 + 3, t, hov ? Blue : White); else s.text (r, c0 + 4, t, hov ? Blue : White);
        }
        if (mk && markAsk >= 0)                                                                    // photo 13:08: Confirmation over the Mark window
        {
            const int bx = 90, by = 60, bw = 444, bh = 72;
            s.fill (bx + 8, by + 4, bw, bh, Black);
            s.fill (bx, by, bw, bh, Black); s.fill (bx + 2, by + 1, bw - 4, bh - 2, White); s.fill (bx + 6, by + 3, bw - 12, bh - 6, Black);
            s.dither (bx + 8, by + 4, bw - 16, bh - 8, Black, Blue);
            s.fill (bx + 8, 8 * kCellH, bw - 16, kCellH, White); s.text (8, 7, "Confirmation", Black);
            std::string nm = markName(); if (! nm.empty() && nm[0] == '*') nm = nm.substr (1);
            nm.resize (16, ' ');
            char num[8]; std::snprintf (num, sizeof num, "#%02d", markAsk + 1);
            s.text (10, 7, "[", Cyan); s.text (10, 9, nm, Cyan); s.text (10, 27, "]\x93", Cyan); s.text (10, 29, num, Cyan);     // 0x93 = arrow right (ROM font, as the scan arrows)
            s.text (12, 13, "Overwrite ?", Yellow);
            const int hb = markButton (mx, my);
            static const int kbx[2] = { 202, 314 }, kbw[2] = { 92, 76 };                            // photo 13:08: Yes x 202-293, No x 314-389, y 109-122
            for (int k = 0; k < 2; ++k)
            {
                const bool hot = hb == k + 1; const std::string lb = k == 0 ? "Yes" : "No";
                s.frame (kbx[k], 109, kbw[k], 14, Cyan);                                                // cyan frame, inside the background
                if (hot) s.fill (kbx[k] + 6, 112, kbw[k] - 12, 8, Cyan);       // gap inside the frame: 2 rows above / below = 4 px left / right (rows are shown 2 px high; user 13:51)                               // photo 13:21: a cyan block inside the frame, background visible between (2 px)
                s.textPx (kbx[k] + (kbw[k] - (int) lb.size() * kCellW) / 2, 112, lb, hot ? Magenta : Cyan, kCellW);
                if (hot) ditherText (s, kbx[k], 109, kbw[k], 14);
            }
        }
        return;
    }
    const auto& m = menuOf (menuTab);
    s.fill (x, y, w, h, Black);
    s.fill (x + 2, y + 1, w - 4, h - 2, White);
    s.fill (x + 6, y + 3, w - 12, h - 6, Black);
    s.fill (x + 8, y + 4, w - 16, h - 8, Blue);
    const int c0 = m.col, ix = x + 8, iw = w - 16, tr = (y + 4) / kCellH;
    s.fill (ix, tr * kCellH, iw, kCellH, menuTab == 6 ? Red : Green);                              // Command menu: red title (capture 12.12. 14:23)
    s.text (tr, c0 + 1, m.title, Black);
    for (size_t i = 0; i < m.items.size(); ++i)
    {
        const int r = tr + 2 + rowStep ((int) m.items.size()) * (int) i;
        const bool hov = (int) i == hoverIdx, cur = (int) i == menuCur;
        // video: current item = red text with red bullet; mouse over the current item = red bar, blue text and bullet; mouse over another item = white bar, blue text (user 15.12. 11:46: never black)
        Col col = White;
        if (hov) { s.fill (ix, r * kCellH, iw, kCellH, cur ? Red : White); col = Blue; }
        else if (cur) col = Red;
        if (cur) s.text (r, c0, "\xc2", hov ? Blue : Red);
        s.text (r, c0 + 1, m.items[i].first, col);
    }
}

// ASCII Keyboard dialog (layout from the video of a real S-760): title bar, the name with a red cursor block, four staggered key rows, [Space], buttons at the right
std::vector<int> Ui::selOrder() const
{
    std::vector<int> o;
    if (partOk()) for (size_t i = 0; i < mem().samples.size(); ++i) if (! selSort || slotFilled ((int) i)) o.push_back ((int) i);
    if (selSort) { const auto& sm = mem().samples; std::stable_sort (o.begin(), o.end(), [&] (int a, int b) { return sm[(size_t) a].name < sm[(size_t) b].name; }); }
    return o;
}

// Select Sample window (measured on a screenshot of the real S-760): cyan frame, title bar, <Target> Sample, yellow header, list rows 8-20, buttons Blank / SortABC

// bottom edge of the Select windows (capture 13.12. 11:08, Select Partial): the key row stays visible below the window and its shadow:
// cell 6 of row 24 loses its text but keeps the key background, the last pixel row (y 199) shows the key bars right of the shadow
static void selectBottom (Screen& s, const std::vector<int>& keep)
{
    for (int y = 192; y < 200; ++y) { const Col bg = (Col) s.at (95, y); for (int x = 96; x < 112; ++x) if (x < 104 || y > 195) s.pixel (x, y, bg); }
    for (int x = 112; x < kW; ++x) s.pixel (x, 199, (Col) keep[(size_t) (x - 112)]);
}
void Ui::drawSelectSample (Screen& s) const
{
    std::vector<int> keep; for (int x = 112; x < kW; ++x) keep.push_back ((int) s.at (x, 199));
    Col edge[8][88]; for (int dx = 0; dx < 8; ++dx) for (int dy = 0; dy < 88; ++dy) edge[dx][dy] = (Col) s.at (96 + dx, 112 + dy);      // photo 13.55: the graphics of the page run up to the window edge (x 104), only whole text cells are hidden
    s.cellFill (4, 6, 34, 20, Blue); s.cellFill (24, 7, 33, 1, Blue);                   // text cells
    for (int dx = 0; dx < 8; ++dx) for (int dy = 0; dy < 88; ++dy) s.pixel (96 + dx, 112 + dy, edge[dx][dy]);
    // frame measured on the real unit: sides black 2 / cyan 4 / black 2 px, top + bottom black 1 / cyan 2 / black 1 px; shadow black 8 px right, 4 px below
    s.fill (112, 40, 525, 159, Black);                                                  // shadow (window shifted by 8 / 4)
    s.fill (104, 36, 528, 160, Black);
    s.fill (106, 37, 524, 158, Cyan);
    s.fill (110, 39, 516, 154, Black);
    s.fill (112, 40, 512, 152, Blue);
    selectBottom (s, keep);
    s.cellFill (5, 7, 32, 1, Cyan); s.text (5, 10, "Select Sample", Black);      // title black (capture Select Partial 13.12., same window, Rule 4)
    s.text (6, 8, "<Target>", Cyan); s.text (6, 17, "Sample", Cyan);
    s.cellFill (7, 7, 32, 1, Yellow); s.text (7, 8, "No.", Blue); s.text (7, 17, "Name", Blue); s.text (7, 30, "Time", Blue); s.text (7, 35, "Key", Blue);
    const auto ord = selOrder();
    const int curRow = selCur >= 0 ? selCur : smpTarget >= 0 ? smpTarget : freeSlotIdx();       // current entry: red
    for (int r = 0; r < 13; ++r)
    {
        const int i = selTop + r;
        if (i >= 512) break;
        const Col rc = i == curRow ? Red : White;
        s.field (8 + r, 8, 3, std::to_string (i + 1), rc, -1, Align::Right); for (int k = 0; k < 2; ++k) s.fill (184, (8 + r) * kCellH + 1 + 4 * k, 4, 3, rc);   // dotted separator (measured: 4 px wide, 3 on / 1 off)
        if (i < (int) ord.size() && slotFilled (ord[(size_t) i]))
        {
            const auto& sm = mem().samples[(size_t) ord[(size_t) i]];
            s.text (8 + r, 13, sm.name, rc);
            s.field (8 + r, 30, 4, timeStr (sm.sec), rc, -1, Align::Right);
            s.text (8 + r, 35, noteName (sm.key), rc);
        }
        else                                                                            // empty position (screenshot of an empty volume): "-   :", number, 0,0, C_4
        {
            s.text (8 + r, 13, "-", rc); s.text (8 + r, 16, ":", rc);
            s.field (8 + r, 26, 3, std::to_string (i + 1), rc, -1, Align::Right);
            s.field (8 + r, 30, 4, "0,0", rc, -1, Align::Right);
            s.text (8 + r, 35, "C_4", rc);
        }
    }
    if (! ascii && mx >= 7 * kCellW && mx < 40 * kCellW && my / kCellH >= 8 && my / kCellH < 21 && selTop + my / kCellH - 8 < 512)      // user 11.12.: mouse over No., Name and Key of a row (white field, blue text, like the Select Patch list); Time is not lit
    {
        const int rr = my / kCellH, i = selTop + rr - 8, c = mx / kCellW;
        const bool fl = i < (int) ord.size() && slotFilled (ord[(size_t) i]);
        const DiskVolume::Smp* sm = fl ? &mem().samples[(size_t) ord[(size_t) i]] : nullptr;
        if (c >= 8 && c < 11) { s.cellFill (rr, 8, 3, 1, White); s.field (rr, 8, 3, std::to_string (i + 1), Blue, (int) White, Align::Right); }
        else if (c >= 13 && c < 29)
        {
            s.cellFill (rr, 13, 16, 1, White);
            if (sm) s.text (rr, 13, sm->name, Blue); else { s.text (rr, 13, "-", Blue); s.text (rr, 16, ":", Blue); s.field (rr, 26, 3, std::to_string (i + 1), Blue, (int) White, Align::Right); }
        }
        else if (c >= 35 && c < 38) { s.cellFill (rr, 35, 3, 1, White); s.text (rr, 35, sm ? noteName (sm->key) : "C_4", Blue); }
    }
    {   // buttons: mouse over = the field inside the frame is filled cyan, text blue (same as Select Patch; GUESS 11.12.: not seen on this list)
        struct B { int x, w, col; const char* txt; };
        const B bt[2] = { { 122, 92, smpFor >= 0 && smpFor < 4 ? 9 : smpFor == 20 ? 9 : 8, smpFor >= 0 && smpFor < 4 ? "Off" : smpFor == 20 ? "---" : "Blank" }, { 234, 124, 15, "SortABC" } };   // manual Adv. 5-12: F3 Blank / Set Off (SMT) / --- (Sample Dump)
        for (const auto& b : bt)
        {
            const bool hv = mx >= b.x && mx < b.x + b.w && my >= 173 && my < 187 && ! ascii;
            s.frame (b.x, 173, b.w, 14, Cyan);
            if (hv) s.fill (b.col * kCellW - ((b.w - 12) - (int) std::strlen (b.txt) * kCellW) / 2, 176, b.w - 12, 8, Cyan);
            s.text (22, b.col, b.txt, hv ? Blue : Cyan);
        }
    }
}

bool Ui::selectClick (int x, int y, int dir)
{
    const int r = y / kCellH, c = x / kCellW;
    const auto ord = selOrder();
    if (smpFor >= 0)                                                                 // sample for a slot / source (left = Sel, right = Name; GUESS: like Select Patch)
    {
        if (r >= 8 && r < 21 && c >= 7 && c < 40)
        {
            const int i = selTop + (r - 8);
            if (i >= (int) ord.size() || ! slotFilled (ord[(size_t) i])) return true;
            const int q = ord[(size_t) i];
            if (dir > 0) { patNameIdx = 30000 + q; std::string n = mem().samples[(size_t) q].name; while (! n.empty() && n.back() == ' ') n.pop_back(); asciiBuf = n; asciiOw = true; asciiCur = std::min (15, (int) n.size()); ascii = true; return true; }
            if (smpFor < 4) { auto& v = mem(); if (curPartial >= 0 && curPartial < (int) v.partials.size()) { v.partials[(size_t) curPartial].smp[smpFor] = q; if (onSound) onSound (std::make_shared<const DiskVolume> (v)); } }
            else if (smpFor == 10) inS1 = q; else if (smpFor == 11) inS2 = q; else if (smpFor == 20) sys.srcSmp = q;
            else if (smpFor == 30) { cmdSrc1 = q; cmdMsg.clear(); } else if (smpFor == 31) { cmdSrc2 = q; cmdMsg.clear(); }    // Set Stereo/Mono Source1 / Source2
            selSample = false; smpFor = -1; return true;
        }
        if (x >= 122 && x < 214 && y >= 173 && y < 187 && smpFor >= 30)                        // Set Stereo/Mono: Blank = first free sample number (user 17:00)
        { (smpFor == 30 ? cmdSrc1 : cmdSrc2) = freeSlotIdx(); cmdMsg.clear(); selSample = false; smpFor = -1; return true; }
        if (x >= 122 && x < 214 && y >= 173 && y < 187 && smpFor != 20)               // Set Off: the SMT slot without a sample (manual Adv. 5-12); Sample Dump: no function
        {
            if (smpFor < 4) { auto& v = mem(); if (curPartial >= 0 && curPartial < (int) v.partials.size()) { v.partials[(size_t) curPartial].smp[smpFor] = -1; if (onSound) onSound (std::make_shared<const DiskVolume> (v)); } }
            selSample = false; smpFor = -1; return true;
        }
        if (x >= 234 && x < 358 && y >= 173 && y < 187) { selSort = ! selSort; selTop = 0; selCur = -1; return true; }
        if (x < 104 || x > 631 || y < 36 || y > 195) { selSample = false; smpFor = -1; }
        return true;
    }
    if (r >= 8 && r < 21 && c >= 7 && c < 40)
    {
        const int i = selTop + (r - 8);
        if (i < 512) smpTarget = i == freeSlotIdx() ? -1 : i;
        if ((i >= (int) ord.size() || ! slotFilled (ord[(size_t) i])) && i < 512) { selCur = i; asciiOw = true; asciiBuf = "NEW:Unnamed"; ascii = true; asciiCur = 11; }
        else if (i < (int) ord.size()) { selCur = i; asciiOw = true; asciiBuf = mem().samples[(size_t) ord[(size_t) i]].name; while (! asciiBuf.empty() && asciiBuf.back() == ' ') asciiBuf.pop_back(); ascii = true; asciiCur = std::min (15, (int) asciiBuf.size()); }
        return true;
    }
    if (x >= 122 && x < 214 && y >= 173 && y < 187) { selCur = -1; asciiOw = true; asciiBuf = "NEW:Unnamed"; ascii = true; asciiCur = std::min (15, (int) asciiBuf.size()); return true; }      // Blank: a new sample
    if (x >= 234 && x < 358 && y >= 173 && y < 187) { selSort = ! selSort; selTop = 0; selCur = -1; return true; }                                                  // SortABC
    if (x < 104 || x > 631 || y < 36 || y > 195) { selSample = false; return true; }
    (void) dir;
    return true;
}



std::vector<int> Ui::patOrder() const
{
    std::vector<int> o;
    if (patPart == -2)                                                                 // Select Performance (photo 09.12.): same window as Select Patch
    {
        const int np = playCount() > 0 ? (int) mem().perfNames.size() : 0;
        for (int i = 0; i < np && i < kPerfSlots; ++i) o.push_back (i);
        if (patSort == 1)
        {
            auto low = [] (std::string t) { for (auto& ch : t) ch = (char) std::tolower ((unsigned char) ch); return t; };
            std::stable_sort (o.begin(), o.end(), [&] (int a, int b) { return low (mem().perfNames[(size_t) a]) < low (mem().perfNames[(size_t) b]); });
        }
        return o;
    }
    if (patPart == -4)                                                                 // Select Partial (GUESS 13.12.: same window as Select Patch)
    {
        const int np = (memLoaded || floppy.ok) ? (int) mem().partials.size() : 0;
        for (int i = 0; i < np && i < kPtSlots; ++i) o.push_back (i);
        if (patSort == 1)
        {
            auto low = [] (std::string t) { for (auto& ch : t) ch = (char) std::tolower ((unsigned char) ch); return t; };
            std::stable_sort (o.begin(), o.end(), [&] (int a, int b) { return low (mem().partials[(size_t) a].name) < low (mem().partials[(size_t) b].name); });
        }
        return o;
    }
    const int n = patchCount();
    for (int i = 0; i < n && i < kPatSlots; ++i) o.push_back (i);
    if (patSort == 1)
    {
        auto low = [] (std::string t) { for (auto& ch : t) ch = (char) std::tolower ((unsigned char) ch); return t; };
        std::stable_sort (o.begin(), o.end(), [&] (int a, int b) { return low (mem().patchNames[(size_t) a]) < low (mem().patchNames[(size_t) b]); });
    }
    else if (patSort == 2)
    {
        const auto& pc = mem().patchPc;
        std::stable_sort (o.begin(), o.end(), [&] (int a, int b) { return (a < (int) pc.size() ? pc[(size_t) a] : a) < (b < (int) pc.size() ? pc[(size_t) b] : b); });
    }
    return o;
}

double Ui::blkSec (const std::set<int>& sm) const
{
    double t = 0;
    for (int sx : sm) { const auto& s = mem().samples[(size_t) sx]; t += s.blocks * (s.fcode == 4 ? 0.096 : 0.1); }
    return t;
}
double Ui::volSec() const       // Used of the volume = the same sum over all samples (test disk: 21.76 -> "21,8" like the photos)
{
    std::set<int> all; for (size_t i = 0; i < mem().samples.size(); ++i) all.insert ((int) i);
    return blkSec (all);
}
double Ui::patchSec (int pi) const
{
    const auto& v = mem();
    if (pi < 0 || pi >= (int) v.patchKey.size()) return 0;
    std::set<int> sm;
    for (int k = 0; k < 88; ++k)
    {
        const int pt = v.patchKey[(size_t) pi][(size_t) k];
        if (pt < 0 || pt >= (int) v.partials.size()) continue;
        for (int q = 0; q < 4; ++q) { const int sx = v.partials[(size_t) pt].smp[q]; if (sx >= 0 && sx < (int) v.samples.size()) sm.insert (sx); }
    }
    return std::floor (blkSec (sm) * 10.0 + 0.5) / 10.0;       // photos 09.12. (Select Patch, all 7 patches of the test disk): sum of the blocks of the distinct samples * 0.1 s (rate code 4: * 0.096), rounded to 0.1
}

// Select Patch (screenshot of the real unit): same window as Select Sample; <Target> Part # n, columns No. / Name / Time / PG#; buttons Off, SortABC, SortPG#, Renum
void Ui::drawSelectPatch (Screen& s) const
{
    std::vector<int> keep; for (int x = 112; x < kW; ++x) keep.push_back ((int) s.at (x, 199));
    Col edge[8][88]; for (int dx = 0; dx < 8; ++dx) for (int dy = 0; dy < 88; ++dy) edge[dx][dy] = (Col) s.at (96 + dx, 112 + dy);
    s.cellFill (4, 6, 34, 20, Blue); s.cellFill (24, 7, 33, 1, Blue);
    for (int dx = 0; dx < 8; ++dx) for (int dy = 0; dy < 88; ++dy) s.pixel (96 + dx, 112 + dy, edge[dx][dy]);
    if (pageId == "PerfPlay1" && kbdOn) { s.fill (96, 144, 8, 2, Black); s.fill (96, 182, 8, 2, Black); }       // photo: the black keyboard frame reaches the window edge
    s.fill (112, 40, 525, 159, Black);                                                  // shadow: as Select Sample (measured; capture Select Partial 13.12.)
    s.fill (104, 36, 528, 160, Black);
    s.fill (106, 37, 524, 158, Cyan);
    s.fill (110, 39, 516, 154, Black);
    s.fill (112, 40, 512, 152, Blue);
    selectBottom (s, keep);
    const bool pf = patPart == -2, pt = patPart == -4;
    const int slots = pf ? kPerfSlots : pt ? kPtSlots : kPatSlots;
    s.cellFill (5, 7, 32, 1, Cyan); s.text (5, 10, pf ? "Select Performance" : pt ? "Select Partial" : "Select Patch", Black);          // capture 13.12. 11:08 (Select Partial): title black on cyan; same window -> also Patch / Performance (Rule 4)
    s.text (6, 8, "<Target>", Cyan); s.text (6, 17, pf ? std::string ("Performance") : pt ? (ptFor == 1 ? std::string ("Split ") + noteName (curNote) : std::string ("Partial")) : patPart == -3 ? std::string ("Patch") : "Part # " + std::to_string (patPart + 1), Cyan);
    s.cellFill (7, 7, 32, 1, Yellow); s.text (7, 8, "No.", Blue); s.text (7, 17, "Name", Blue); s.text (7, 30, "Time", Blue); if (! pt) s.text (7, 35, "PG#", Blue);
    const auto ord = patOrder();
    int curRow = patCur;                                                             // current entry: red (the patch of the part)
    if (curRow < 0 && pf) { for (size_t k = 0; k < ord.size(); ++k) if (ord[k] == curPerf) curRow = (int) k; }
    if (curRow < 0 && (pt || patPart == -3)) { const int ci = pt ? (ptFor == 1 ? splPart - 1 : curPartial) : curPatch; for (size_t k = 0; k < ord.size(); ++k) if (ord[k] == ci) curRow = (int) k; }
    if (curRow < 0 && patPart >= 0) { const int pi = part[patPart].patch; for (size_t k = 0; k < ord.size(); ++k) if (ord[k] == pi) curRow = (int) k; }
    for (int r = 0; r < 13; ++r)
    {
        const int i = patTop + r;
        if (i >= slots) break;
        const Col rc = i == curRow ? Red : White;
        s.field (8 + r, 8, 3, std::to_string (i + 1), rc, -1, Align::Right); for (int k = 0; k < 2; ++k) s.fill (184, (8 + r) * kCellH + 1 + 4 * k, 4, 3, rc);
        if (i < (int) ord.size())
        {
            const int pi = ord[(size_t) i];
            const auto& pc = mem().patchPc;
            if (pt) { std::set<int> sm; for (int q = 0; q < 4; ++q) { const int sx = mem().partials[(size_t) pi].smp[q]; if (sx >= 0 && sx < (int) mem().samples.size()) sm.insert (sx); }
                      s.text (8 + r, 13, mem().partials[(size_t) pi].name.substr (0, 16), rc); s.field (8 + r, 30, 4, timeStr (std::floor (blkSec (sm) * 10.0 + 0.5) / 10.0), rc, -1, Align::Right); continue; }
            if (pf) { s.text (8 + r, 13, mem().perfNames[(size_t) pi].substr (0, 16), rc); s.field (8 + r, 30, 4, usedStr (volSec()), rc, -1, Align::Right); s.field (8 + r, 35, 3, std::to_string (pi + 1), rc, -1, Align::Right); continue; }       // time = Used of the volume (only one performance on the test disk; per-performance value unknown)
            s.text (8 + r, 13, mem().patchNames[(size_t) pi].substr (0, 16), rc);
            s.field (8 + r, 30, 4, timeStr (patchSec (pi)), rc, -1, Align::Right);
            s.field (8 + r, 35, 3, std::to_string ((pi < (int) pc.size() ? pc[(size_t) pi] : pi) + 1), rc, -1, Align::Right);
        }
        else
        {
            s.text (8 + r, 13, "-", rc); s.text (8 + r, 16, ":", rc);
            s.field (8 + r, 26, 3, std::to_string (i + 1), rc, -1, Align::Right);
            s.field (8 + r, 30, 4, "0,0", rc, -1, Align::Right);
            if (! pt) s.field (8 + r, 35, 3, std::to_string (i + 1), rc, -1, Align::Right);
        }
    }
    if (! ascii && mx >= 7 * kCellW && mx < 40 * kCellW && my / kCellH >= 8 && my / kCellH < 21)      // row under the mouse (also an empty one): name field white, text blue (photo 09.12.)
    {
        const int r = my / kCellH - 8, i = patTop + r, rr = 8 + r;
        if (i < slots)
        {
            s.cellFill (rr, 13, 16, 1, White);
            if (i < (int) ord.size())
                s.text (rr, 13, pf ? mem().perfNames[(size_t) ord[(size_t) i]].substr (0, 16) : pt ? mem().partials[(size_t) ord[(size_t) i]].name.substr (0, 16) : mem().patchNames[(size_t) ord[(size_t) i]].substr (0, 16), Blue);
            else { s.text (rr, 13, "-", Blue); s.text (rr, 16, ":", Blue); s.field (rr, 26, 3, std::to_string (i + 1), Blue, (int) White, Align::Right); }
        }
    }
    {   // buttons: mouse over = text cells filled cyan, text blue (photos 09.12.)
        struct B { int x, w, col; std::string txt; };
        const B bt[4] = { { 122, 92, pf || pt ? 8 : 9, pf || pt ? "Blank" : "Off" },      // capture 13.12. 11:08: Select Partial has Blank + SortABC
                           { 234, 124, 15, "SortABC" }, { 378, 124, 24, "SortPG#" }, { 522, 92, 33, "Renum" } };
        for (const auto& b : bt)
        {
            if (pt && b.x >= 378) continue;                                          // Select Partial: no program numbers (GUESS)
            const bool hv = mx >= b.x && mx < b.x + b.w && my >= 173 && my < 187 && ! ascii;
            s.frame (b.x, 173, b.w, 14, Cyan);
            if (hv) s.fill (b.col * kCellW - ((b.w - 12) - (int) b.txt.size() * kCellW) / 2, 176, b.w - 12, 8, Cyan);       // photos: the field inside the button (border 6 px each side; "Off" is a 5-cell label) is filled
            s.text (22, b.col, b.txt, hv ? Blue : Cyan);
        }
    }
}

bool Ui::patchClick (int x, int y, int dir)
{
    const int r = y / kCellH, c = x / kCellW;
    const auto ord = patOrder();
    if (r >= 8 && r < 21 && c >= 7 && c < 40)
    {
        const int i = patTop + (r - 8);
        if (i >= (int) ord.size()) return true;                                      // empty position: nothing to select
        patCur = i;
        const int pi = ord[(size_t) i];
        if (patPart == -2) { if (dir > 0) { patNameIdx = 10000 + pi; std::string n = mem().perfNames[(size_t) pi]; while (! n.empty() && n.back() == ' ') n.pop_back(); asciiBuf = n; asciiOw = true; asciiCur = std::min (15, (int) n.size()); ascii = true; return true; }      // right button: Name (manual OP-760-1 p.4-4)
                             selectPerf (pi); selPatch = false; patCur = -1; patPart = -1; return true; }
        if (patPart == -4)                                                           // Select Partial: left = Sel, right = Name
        {
            if (dir > 0) { patNameIdx = 20000 + pi; std::string n = mem().partials[(size_t) pi].name; while (! n.empty() && n.back() == ' ') n.pop_back(); asciiBuf = n; asciiOw = true; asciiCur = std::min (15, (int) n.size()); ascii = true; return true; }
            if (ptFor == 1) { const std::string kp = pageId; setEnv (41, pi + 1); (void) kp; } else curPartial = pi;
            selPatch = false; patCur = -1; patPart = -1; return true;
        }      // left button: the performance is loaded into the parts (right button: Name, not implemented)
        if (dir > 0)                                                                 // right button: Name
        {
            patNameIdx = pi; std::string n = mem().patchNames[(size_t) pi]; while (! n.empty() && n.back() == ' ') n.pop_back();
            asciiBuf = n; asciiOw = true; asciiCur = std::min (15, (int) n.size()); ascii = true; return true;
        }
        if (patPart == -3) curPatch = pi;                                            // Patch pages: the patch that is edited
        if (patPart >= 0 && playCount() > 0) editPart (patPart, 1, pi - part[patPart].patch);                   // left button: Sel, the patch goes to the part
        selPatch = false; patCur = -1; return true;
    }
    if (patPart == -2 && x >= 122 && x < 214 && y >= 173 && y < 187)                  // Blank (manual Adv. 5-12): a patch without data is chosen (the first unnamed one, else a new one after the last)
    {
        const auto& v = mem(); int q = -1;
        for (int i = 0; i < (int) v.patchNames.size() && q < 0; ++i) { std::string n = v.patchNames[(size_t) i]; while (! n.empty() && n.back() == ' ') n.pop_back(); if (n.empty()) q = i; }
        curPatch = q >= 0 ? q : std::min (127, (int) v.patchNames.size()); splFor = -1;
        selPatch = false; patCur = -1; return true;
    }
    if (patPart == -4 && x >= 122 && x < 214 && y >= 173 && y < 187)                 // Blank (capture 13.12.): GUESS: a new empty partial, named on the ASCII keyboard (as Blank of Select Sample); Patch Split: split without partial
    {
        if (ptFor == 1) { setEnv (41, 0); selPatch = false; patCur = -1; patPart = -1; return true; }
        if ((int) mem().partials.size() >= kPtSlots) return true;
        patNameIdx = 40000; asciiBuf = "NEW:Unnamed"; asciiOw = true; asciiCur = 11; ascii = true; return true;
    }
    if (patPart == -4 && x >= 378 && x < 614 && y >= 173 && y < 187) return true;
    if (patPart == -3 && x >= 122 && x < 214 && y >= 173 && y < 187) return true;       // Patch pages: Off does nothing
    if (x >= 122 && x < 214 && y >= 173 && y < 187) { if (patPart >= 0 && playCount() > 0) editPart (patPart, 1, -1 - part[patPart].patch); selPatch = false; patCur = -1; return true; }   // Off
    if (x >= 234 && x < 358 && y >= 173 && y < 187) { patSort = patSort == 1 ? 0 : 1; patTop = 0; patCur = -1; return true; }                                                   // SortABC
    if (x >= 378 && x < 502 && y >= 173 && y < 187) { patSort = patSort == 2 ? 0 : 2; patTop = 0; patCur = -1; return true; }                                                   // SortPG#
    if (x >= 522 && x < 614 && y >= 173 && y < 187)                                                                                                                              // Renum: program numbers = position in the list
    {
        if (patchCount() > 0) { auto& pc = mem().patchPc; if ((int) pc.size() < patchCount()) pc.resize ((size_t) patchCount(), 0); for (size_t k = 0; k < ord.size(); ++k) pc[(size_t) ord[k]] = (int) k; sendAllParts(); }
        return true;
    }
    if (x < 104 || x > 631 || y < 36 || y > 195) { selPatch = false; patCur = -1; patPart = -1; return true; }
    (void) dir;
    return true;
}

void Ui::drawAscii (Screen& s) const
{
    // window: white frame (6 px at the sides, 2 px above / below), black shadow right and below, dark (dithered) interior, grey title bar
    s.cellFill (9, 3, 34, 12, Blue);                                                    // text cells under the window (incl. shadow) are hidden
    // frame measured on the real unit: sides black 2 / white 4 / black 2 px, top + bottom black 1 / white 2 / black 1 px; shadow black 8 px right, 4 px below
    s.fill (64, 80, 528, 88, Black);                                                    // shadow (window shifted by 8 / 4)
    s.fill (56, 76, 528, 88, Black);
    s.fill (58, 77, 524, 86, White);
    s.fill (62, 79, 516, 82, Black);
    s.fill (64, 80, 512, 80, Black); s.dither (64, 80, 512, 80, Black, Blue);          // interior (rows 10-19), dark dithered
    s.fill (64, 80, 512, 8, White); s.text (10, 6, "ASCII Keyboard", Black);
    s.cellFill (12, 6, 16, 1, Blue);                                                    // name field
    s.text (12, 6, asciiBuf, White);
    if (asciiCur < 16) { s.cellFill (12, 6 + asciiCur, 1, 1, Red); if ((size_t) asciiCur < asciiBuf.size() && asciiBuf[(size_t) asciiCur] != ' ') s.text (12, 6 + asciiCur, std::string (1, asciiBuf[(size_t) asciiCur]), White); }
    s.text (12, 24, asciiOw ? "[O.W]" : "[INS]", White); s.text (12, 30, "[DEL]", White);
    const int hr = my / kCellH, hc = mx / kCellW;                                       // key under the pointer: inverse (screenshot)
    for (int r = 0; r < 4; ++r)
        for (int i = 0; kAscRows[r][i]; ++i)
        {
            const int c = 5 + r + 2 * i;
            const bool hv = mx >= 0 && hr == 14 + r && hc == c;
            if (hv) s.cellFill (14 + r, c, 1, 1, White);
            s.text (14 + r, c, std::string (1, kAscRows[r][i]), hv ? Black : White);
        }
    s.text (14, 31, "[BS]", White); s.text (16, 31, "[CR]", White);
    s.text (18, 14, "[Space]", White);
    s.text (18, 5, "\x94\x92", White);                                                  // down / up arrows (names of the sample list)
    s.text (18, 31, "\x91", White); s.text (18, 34, "\x93", White);                       // cursor left / right
}

// text entry exactly like the name boxes of the S-550 module: the name is a fixed field (16 cells); [O.W] overwrites the cell under the cursor and moves on
// (the cursor stops at the last cell), Backspace steps back and blanks that cell, Delete blanks the cell under the cursor; [INS] inserts / removes with shifting.
bool Ui::asciiKey (int code)                                                    // Make (new Volume ID): only 3 characters can be entered
{
    const bool r = asciiKeyRaw (code);
    return r;
}

bool Ui::asciiKeyRaw (int code)
{
    constexpr int N = 16;
    const bool sp = (code & kSpecialKey) != 0;                                   // editing keys carry kSpecialKey (their codes 35-46 are also the characters # $ % \' .)
    const int c = code & 0xfff;
    const int cmd = (sp || c == 8 || c == 13 || c == 27) ? c : -1;               // BS, CR, Esc, arrows, Home, End, Delete
    const int ch = (! sp && c >= 32 && c < 127) ? c : -1;                        // a typed character
    auto trimmed = [&] { std::string t = asciiBuf; while (! t.empty() && t.back() == ' ') t.pop_back(); return t; };
    auto pad = [&] { if ((int) asciiBuf.size() < N) asciiBuf.resize (N, ' '); };
    if (cmd == 27) { ascii = false; patNameIdx = -1; return true; }                                                                // Esc: leave (Exit)
    if (cmd == 13 && patNameIdx == 9001)                                                                           // Return on Make: the first (up to 3) characters are the new Volume ID
    {
        std::string n = trimmed(); const size_t p = n.find (':'); if (p != std::string::npos) n = n.substr (0, p);
        n = n.substr (0, 3); while (! n.empty() && n.back() == ' ') n.pop_back(); while (! n.empty() && n.front() == ' ') n.erase (0, 1);
        if (! n.empty())
        {
            auto& v = volIds(); if (std::find (v.begin(), v.end(), n) == v.end()) { size_t k = 0; while (k < v.size() && ! (v[k][0] >= '0' && v[k][0] <= '9') && v[k] < n) ++k; v.insert (v.begin() + (long) k, n); }
            if (pageId == "SysVolID") sys.vid = n; else if (pageId == "DiskSave") { svId = n; svHdMark.clear(); } else { idSel = n; diskMarks = 0; }
            overlay = Overlay::None; hoverIdx = -1;
        }
        patNameIdx = -1; ascii = false; return true;
    }
    if (cmd == 13 && patNameIdx >= 9100 && patNameIdx <= 9102)                                                                           // Return on the Load Wave name
    {
        std::string n = trimmed();
        if (! n.empty()) { n = n.substr (0, 16); if (patNameIdx == 9101) wvPartName = n; else if (patNameIdx == 9102) wvPatchName = n; else { if (wvPartName == wvName) wvPartName = n; if (wvPatchName == wvName) wvPatchName = n; wvName = n; } }
        patNameIdx = -1; ascii = false; return true;
    }
    if (cmd == 13 && patNameIdx == 9000)                                                                           // Return on the Volume Name (System Volume ID): "ID:name" of the memory volume
    {
        std::string n = trimmed();
        if (! n.empty() && memLoaded) { const size_t p = n.find (':'); if (p != std::string::npos && p > 0) { mem().id = n.substr (0, p); mem().name = n.substr (p + 1); } else mem().name = n; }
        patNameIdx = -1; ascii = false; return true;
    }
    if (cmd == 13 && patNameIdx == 40000)                                                                          // Return after Blank of Select Partial: the new partial (GUESS)
    {
        std::string n = trimmed(); if (n.empty()) n = "NEW:Unnamed"; n.resize (16, ' ');
        if (! memLoaded && floppy.ok && ! floppy.volumes.empty()) { memVol = floppy.volumes[0]; memLoaded = true; }
        auto& v = mem(); DiskVolume::Partial np; np.name = n; v.partials.push_back (np); v.nPartial = (int) v.partials.size();
        curPartial = (int) v.partials.size() - 1;
        if (onSound) onSound (std::make_shared<const DiskVolume> (v));
        patNameIdx = -1; ascii = false; selPatch = false; patCur = -1; patPart = -1; return true;
    }
    if (cmd == 13 && patNameIdx >= 10000)                                                                          // Return on a performance / partial / sample name (List/Name switch, right button)
    {
        std::string n = trimmed();
        if (! n.empty())
        {
            n.resize (16, ' '); auto& v = mem(); const int k = patNameIdx % 10000;
            if (patNameIdx < 20000) { if (k < (int) v.perfNames.size()) v.perfNames[(size_t) k] = n; }
            else if (patNameIdx < 30000) { if (k < (int) v.partials.size()) v.partials[(size_t) k].name = n; }
            else if (k < (int) v.samples.size()) v.samples[(size_t) k].name = n;
        }
        patNameIdx = -1; ascii = false; return true;
    }
    if (cmd == 13 && patNameIdx >= 0)                                                                              // Return on a patch name: the patch is renamed
    {
        if (patNameIdx < patchCount() && ! trimmed().empty()) { std::string n = trimmed(); n.resize (16, ' '); mem().patchNames[(size_t) patNameIdx] = n; }
        patNameIdx = -1; ascii = false; return true;
    }
    if (cmd == 13) { asciiBuf = trimmed(); sampName = asciiBuf.empty() ? "NEW:Unnamed" : asciiBuf; ascii = false; selSample = false; return true; }   // Return = [CR]
    asciiCur = std::max (0, std::min (asciiCur, N - 1));
    if (asciiOw)
    {
        pad();
        if (cmd == 8)       { if (asciiCur > 0) --asciiCur; asciiBuf[(size_t) asciiCur] = ' '; }                // Backspace = [BS]
        else if (cmd == 46) { asciiBuf[(size_t) asciiCur] = ' '; }                                                // Delete = [DEL]
        else if (ch >= 0)   { asciiBuf[(size_t) asciiCur] = (char) ch; asciiCur = std::min (N - 1, asciiCur + 1); }
    }
    else
    {
        if (cmd == 8)       { if (asciiCur > 0 && asciiCur <= (int) asciiBuf.size()) asciiBuf.erase ((size_t) --asciiCur, 1); }
        else if (cmd == 46) { if (asciiCur < (int) asciiBuf.size()) asciiBuf.erase ((size_t) asciiCur, 1); }
        else if (ch >= 0)
        {
            if ((int) asciiBuf.size() >= N) { if (asciiBuf.back() != ' ') return true; asciiBuf.pop_back(); }     // full: only when the last cell is blank
            asciiBuf.insert ((size_t) std::min (asciiCur, (int) asciiBuf.size()), 1, (char) ch); asciiCur = std::min (N - 1, asciiCur + 1);
        }
    }
    if (cmd == 37) asciiCur = std::max (0, asciiCur - 1);
    else if (cmd == 39) asciiCur = std::min (N - 1, asciiCur + 1);
    else if (cmd == 36) asciiCur = 0;
    else if (cmd == 35) asciiCur = std::min (N - 1, (int) trimmed().size());
    return true;
}

bool Ui::key (int c) { if ((svSt == SvSt::NameAsk || svSt == SvSt::CantExec) && c == 27) { svSt = SvSt::Idle; return true; } if (ascii) return asciiKey (c); if (selSample && c == 27) { selSample = false; return true; } if (selPatch && c == 27) { selPatch = false; patCur = -1; patPart = -1; return true; } return false; }

bool Ui::asciiClick (int x, int y, int dir)
{
    const int r = y / kCellH, c = x / kCellW;
    if (r >= 14 && r <= 17)
        for (int i = 0; kAscRows[r - 14][i]; ++i)
            if (c == 5 + (r - 14) + 2 * i) { char ch = kAscRows[r - 14][i]; if (dir > 0 && ch >= 'a' && ch <= 'z') ch = (char) (ch - 32); return asciiKey ((unsigned char) ch); }
    if (r == 18 && c >= 14 && c < 21) return asciiKey (' ');
    if (r == 12 && c >= 30 && c < 35) return asciiKey (46 | kSpecialKey);                                                       // [DEL]
    if (r == 12 && c >= 24 && c < 29) { asciiOw = ! asciiOw; return true; }                                       // [O.W] overwrite / insert
    if (r == 14 && c >= 31 && c < 35) return asciiKey (8);                                                        // [BS]
    if (r == 16 && c >= 31 && c < 35) return asciiKey (13);                                                       // [CR]
    if (r == 18 && c == 31) return asciiKey (37 | kSpecialKey);
    if (r == 18 && c == 34) return asciiKey (39 | kSpecialKey);
    if (r == 12 && c >= 6 && c < 22) { asciiCur = std::min (15, c - 6); return true; }       // click in the name: cursor
    if (x < 58 || x > 584 || y < 77 || y > 163) { ascii = false; patNameIdx = -1; return true; }                                  // (Select Sample stays)                                  // outside: cancel
    return true;
}

void Ui::drawBoot (Screen& s) const
{
    s.clear (Blue);
    if (bootStage == 1)                                                      // System Initialize (photo of the real unit, 01.12.)
    {
        static const char* const kLogo[] = {
#include "FontS760Boot.inc"
        };
        {   // title S-MULATOR (pixel image of the user: 76 x 16, every pixel 4 x 1 logical px = 2:1 in the window like the template), S yellow, the rest and the underline white, black shadow like the real logo
            const int n = (int) (sizeof kLogo / sizeof kLogo[0]), x0 = 320 - 152, y0 = 32;
            for (int pass = 0; pass < 2; ++pass)
                for (int r = 0; r < n; ++r)
                    for (int c = 0; kLogo[r][c] != 0; ++c)
                        if (kLogo[r][c] == '#') s.fill (x0 + 4 * c + (pass == 0 ? 2 : 0), y0 + r + (pass == 0 ? 1 : 0), 4, 1, pass == 0 ? Black : (c <= 11 && r < 15 ? Yellow : White));      // the big S yellow, the rest and the underline white
        }
        s.fill (9, 68, 621, 1, Cyan); s.fill (9, 114, 621, 1, Cyan); s.fill (9, 68, 1, 47, Cyan); s.fill (629, 68, 1, 47, Cyan);   // empty progress frame
        static const char* const kSys[4] = { "S-550 Ver. 1.00", "S-760 Ver. 2.24", "-----------------", "-----------------" };     // text between the brackets
        const int hl = bootLine (mx, my);
        for (int i = 0; i < 4; ++i)
        {
            s.textPx (152, 75 + 8 * i, "[", Cyan, 16); s.textPx (152 + 20 * 16, 75 + 8 * i, "]", Cyan, 16);                 // brackets stay cyan
            s.textPx (152 + 2 * 16, 75 + 8 * i, kSys[i], i >= 2 ? Cyan : i == hl ? Red : Yellow, 16);                        // only the entry text: yellow, red under the pointer
        }
        s.text (17, 11, "System initialized", Magenta);                         // user 19.12. 17:57: there is no progress to show (was "System Initialize in progress"); centred (GUESS)
        s.text (20, 3, "Controller [Mouse+CRT] SCSI ID [7]", Yellow);
    }
    else if (bootStage == 2)
    {
        s.text (3, 8, "Roland", White); s.text (3, 14, "DIGITAL SAMPLER", Cyan);
        s.text (5, 16, "S-760", Yellow);
        s.fill (28, 64, 580, 1, Cyan); s.fill (28, 112, 580, 1, Cyan); s.fill (28, 64, 2, 49, Cyan); s.fill (606, 64, 2, 49, Cyan);
        s.text (10, 6, "S-760 System Disk     Ver. 2.24", White);
        s.text (12, 10, "Copyright    Roland", White);
        s.text (15, 11, "System Loading", Cyan); s.text (15, 26, "0", Cyan);
        s.text (18, 4, "Controller [Mouse+CRT] SCSI ID [7]", White);
    }
    else
    {
        s.text (1, 1, "Wave Memory :", White); s.text (1, 20, "32Mbyte 147,6sec", White);
    }
}

void Ui::render (Screen& s) const
{
    syncEngine();
    if (bootStage > 0)
    {
        drawBoot (s);
        if (! externalPointer && ! hidesPointer() && mx >= 0 && my >= 0) { s.fill (mx - 8, my, 8, 1, White); s.fill (mx + 2, my, 8, 1, White); s.fill (mx, my - 4, 2, 4, White); s.fill (mx, my + 1, 2, 4, White); }      // the same cross as on the pages (start screen: hidden only over the entries)
        return;
    }
    const bool dlgOpen = selSample || selPatch || ascii;                                   // user 11.12.: the page behind an open list / keyboard is inactive: no mouse over there
    const int smx = mx, smy = my;
    if (dlgOpen) { auto* me = const_cast<Ui*> (this); me->mx = -1; me->my = -1; }
    drawFrame (s);
    if (pageId == "PerfPlay1") drawPerformPlay (s);
    else if (pageId == "ModMon") drawModuleMonitor (s);
    else if (pageId == "ListenDelete") drawListenDelete (s);
    else if (pageId == "ChannelConv") drawChannelConv (s);
    else if (pageId == "CopyMidiEQ") drawCopyMidiEQ (s);
    else if (pageId == "QuickLoad") drawQuickLoad (s);
    else if (pageId == "QLoadSel") drawQLoadSel (s);
    else if (pageId == "MidiMonitor") drawMidiMonitor (s);
    else if (pageId == "MidiFilter") drawMidiFilter (s);
    else if (pageId == "PerfEQ") drawPerformEQ (s);
    else if (pageId == "DiskLoad" || pageId == "DiskUtility") drawDiskLoad (s);
    else if (pageId == "DiskVolDump") { drawOsPage (s); drawVolDump (s); }
    else if (pageId == "DiskSave") drawDiskSave (s);
    else if (pageId == "DiskSaveSys" || pageId == "DiskOptimize" || pageId == "DiskConvert") drawDiskSys (s);
    else if (pageId == "LoadImg") drawLoadImg (s);
    else if (pageId == "LoadWave") drawLoadWave (s);
    else if (pageId == "PatchSplit") drawPatchSplit (s);
    else if (isPatchPage()) { drawOsPage (s); drawPatchCommon (s); }
    else if (pageId == "PartialQS") { drawOsPage (s); drawPartialQS (s); }
    else if (isSysPrm()) { drawOsPage (s); drawSysPrm (s); }
    else if (isQs()) { drawOsPage (s); drawPerfQS (s); }
    else if (pageId == "SysLDSV")
    {
        {
            s.text (4, 1, "Wave Memory", Cyan); s.text (4, 14, "[Total:", Cyan); s.text (4, 22, "32Mbyte,", Cyan); s.text (4, 31, "363,8sec", Cyan); s.text (4, 38, "]", Cyan);       // photo
            s.text (9, 8, "S-760 System Parameter", Yellow);
            s.text (11, 9, "[", Cyan); s.text (11, 11, "-----------------", Cyan); s.text (11, 29, "]", Cyan);                                           // photo: empty parameter name
            drawKeys (s, { "LoadPRM", "---", "SavePRM", "---", "VolInfo" });
            const std::string bk = sysBackup.empty() ? Ui().sysText() : sysBackup;
            if (! ldsvMsg.empty()) s.text (14, 10, ldsvMsg, Red);                                                     // "Complete" after Load / Save (GUESS)
            else if (sysText() != bk) s.text (14, 10, "SysPRM are Edited", Red);                                     // manual: shown when the backup differs (position / colour GUESS)
        }
    }
    else drawOsPage (s);                                             // all other pages: layout from the system disk
    { int a, sx, sy; if (symKind (mx, my, a, sx, sy)) symbolHoverAt (s, sx, sy); }      // the other List/Name switches: framed the same way (Rule 4)
    if (onSampSym (mx, my)) symbolHover (s, 32);                     // List/Name switch of every sample page: framed, symbol filled (as Sampling / Loop, photo; Rule 4)
    drawMenu (s);
    if (dlgOpen) { auto* me = const_cast<Ui*> (this); me->mx = smx; me->my = smy; }
    if (pageId == "DiskSave" || svSt == SvSt::NameAsk || svSt == SvSt::CantExec) drawSaveDialog (s);
    if (selSample) drawSelectSample (s);
    if (selPatch) drawSelectPatch (s);
    if (ascii) drawAscii (s);
    if (! externalPointer && ! hidesPointer() && mx >= 0 && my >= 0)                     // mouse pointer: measured on a photo of the real unit (in the app it is drawn by the window, so it may reach beyond the screen)
    {
        // thin continuous cross, 18 px wide x 9 rows high on the 640x200 screen, one dark pixel in the middle; vertical stroke 2 px wide, horizontal 1 row = equally thick on the stretched screen
        // the middle is a transparent square (not painted: the background shows through), as large as the line thickness = 2 px x 1 row
        s.fill (mx - 8, my, 8, 1, White); s.fill (mx + 2, my, 8, 1, White);      // horizontal arms left / right of the hole
        s.fill (mx, my - 4, 2, 4, White); s.fill (mx, my + 1, 2, 4, White);      // vertical arms above / below the hole
    }
}

// ---------------------------------------------------------------------------------------------------- Sampling: the host input is recorded
double Ui::smpCost() const { return (smpMono ? 1.0 : 2.0) * kSmpHz[std::max (0, std::min (5, smpFreq))] / 44100.0; }
int Ui::smpMaxTenths() const { return std::max (0, (int) std::floor (freeSec() / smpCost() * 10.0 + 1e-9)); }
int Ui::smpTimeEff() const { const int m = smpMaxTenths(); return m <= 0 ? 0 : smpTimeMax ? m : std::max (1, std::min (smpTimeT, m)); }
void Ui::smpClampTime() { smpTimeT = smpTimeEff(); }

void Ui::ensureMem()
{
    if (memLoaded || (floppy.ok && ! floppy.volumes.empty())) return;
    floppy = Floppy(); floppy.ok = true; floppy.volumes.resize (1); blankMem = true;           // no disk and nothing loaded: the memory is a blank volume
}

bool Ui::smpArm()
{
    smpMsg.clear();
    const int tt = smpTimeEff();
    if (tt <= 0) { smpMsg = "Memory Full"; return false; }
    RecCfg c;
    c.stereo = ! smpMono; c.secs = tt / 10.0; c.preSec = smpPreH / 100.0;
    c.trigType = smpType; c.trigSrc = smpSrc; c.thr = smpType >= 2 ? 0 : smpThr;
    const std::string e = rec->arm (c, hostRateHz);
    if (! e.empty()) { smpMsg = e; return false; }
    return true;
}

bool Ui::smpPoll()
{
    bool ch = false;
    ++smpAnim;
    rec->monitor.store (smpMon && pageId == "Sampling" && sampSt != SampSt::Done);
    {   // peak marker: stays, then falls back one step every half second
        const int l0 = Recorder::lit (rec->levelL()), r0 = Recorder::lit (rec->levelR());
        if (l0 >= smpPkL) smpPkL = l0; if (r0 >= smpPkR) smpPkR = r0;
        if (++smpPkAge >= 10) { smpPkAge = 0; if (smpPkL > l0) --smpPkL; if (smpPkR > r0) --smpPkR; }
    }
    if (pageId == "Sampling")
    {
        const int l = Recorder::lit (rec->levelL()), r = Recorder::lit (rec->levelR()), st = rec->state(), el = (int) (rec->elapsedSec() * 10.0);
        if (l != smpLitL || r != smpLitR || (sampSt == SampSt::Working && (smpAnim / 5) != smpLastAnim) || smpPkL != smpLastPkL || smpPkR != smpLastPkR || st != smpLastSt || el != smpLastEl) { ch = true; smpLastAnim = smpAnim / 5; smpLastPkL = smpPkL; smpLastPkR = smpPkR; smpLitL = l; smpLitR = r; smpLastSt = st; smpLastEl = el; }
    }
    if (sampSt == SampSt::Working)
    {
        if (rec->state() == Recorder::Done)
        {
            Recorder::Take tk;
            if (rec->take (tk)) { smpStore (tk); sampSt = lastStore.valid ? SampSt::Done : SampSt::Idle; ch = true; }
        }
        else if (rec->state() == Recorder::Idle) { sampSt = SampSt::Idle; ch = true; }          // stopped while it waited for the trigger
    }
    return ch;
}

void Ui::smpStore (Recorder::Take& tk)
{
    lastStore.valid = false;
    ensureMem();
    auto& v = mem();
    const double tr = kSmpHz[std::max (0, std::min (5, smpFreq))];
    const int nch = tk.stereo ? 2 : 1;
    std::vector<float> o[2];
    double peak = 0;
    for (int c = 0; c < nch; ++c)
    {
        EqCfg e; e.on = ! eqBypass; e.hf = kEqHFz (eqHF[c]); e.hg = eqHG[c]; e.lf = kEqLFz (eqLF[c]); e.lg = eqLG[c];
        o[c] = renderChannel (tk.ch[c], tk.hostRate, tr, e, (double) kAttDb (smpAtt));
        for (float x : o[c]) peak = std::max (peak, (double) std::fabs (x));
    }
    if (! smpNormOff && peak > 1e-6) { const float g = (float) (0.99997 / peak); for (int c = 0; c < nch; ++c) for (auto& x : o[c]) x *= g; }
    size_t n = o[0].size();
    int t0 = std::min (smpTarget >= 0 ? smpTarget : freeSlotIdx(), nch == 2 ? 510 : 511);          // the recording goes to the chosen position (stereo: it and the next one)
    double reclaim = 0; for (int c = 0; c < nch; ++c) if (slotFilled (t0 + c)) reclaim += (double) v.samples[(size_t) (t0 + c)].pcm.size() / 44100.0;     // an overwritten sample frees its memory
    const double fr = freeSec() + reclaim;
    n = std::min (n, (size_t) std::max (0.0, std::floor (fr * 44100.0 / nch + 1e-6)));          // never more than the free memory
    if (n < 16) { smpMsg = n == 0 ? "Memory Full" : "Cannot Execute"; return; }
    lastStore.nSamples = (int) v.samples.size(); lastStore.nPartials = (int) v.partials.size();
    lastStore.nSampleCnt = v.nSample; lastStore.nPartialCnt = v.nPartial; lastStore.memWords = v.mem.size(); lastStore.haveBlocks = v.have.size();
    lastStore.used = v.usedSec; lastStore.ld = ldIntSec; lastStore.partialAt = -1; lastStore.slot0 = t0; lastStore.nSlots = nch; lastStore.replaced.clear();
    std::string base = ! sampName.empty() ? sampName : slotFilled (t0) && smpTarget >= 0 ? v.samples[(size_t) t0].name : std::string ("NEW:Unnamed");
    { const size_t e = base.find_last_not_of (' '); base = e == std::string::npos ? std::string ("NEW:Unnamed") : base.substr (0, e + 1); }
    if (! smpMono) { base = base.substr (0, 14); base.resize (14, ' '); }
    for (int c = 0; c < nch; ++c)
    {
        DiskVolume::Smp sm;
        sm.name = smpMono ? base.substr (0, 16) : base + (c == 0 ? "-L" : "-R");
        sm.sec = (double) n / tr; sm.key = smpKey; sm.fcode = kSmpFcode[std::max (0, std::min (5, smpFreq))]; sm.loopMode = smpLoopOneShot ? 2 : 0;
        const int nb = (int) ((n + (size_t) kBlockWords - 1) / (size_t) kBlockWords);
        sm.blocks = nb; sm.words = (long) n; sm.pcm.resize (n);
        for (size_t i = 0; i < n; ++i) sm.pcm[i] = (int16_t) std::max (-32768.0f, std::min (32767.0f, std::round (o[c][i] * 32767.0f)));
        sm.startBlock = (int) (v.mem.size() / (size_t) kBlockWords); sm.haveBlocks = nb; sm.complete = true;
        v.have.resize ((size_t) sm.startBlock, 0);
        v.mem.insert (v.mem.end(), sm.pcm.begin(), sm.pcm.end()); v.mem.resize ((size_t) (sm.startBlock + nb) * (size_t) kBlockWords, 0);
        v.have.insert (v.have.end(), (size_t) nb, 1);
        const int slot = t0 + c;
        if ((int) v.samples.size() <= slot) v.samples.resize ((size_t) slot + 1);                    // empty positions in between
        else if (slotFilled (slot))                                                                    // overwrite: the old sample is kept for Retry
        {
            const double oldSec = (double) v.samples[(size_t) slot].pcm.size() / 44100.0;
            lastStore.replaced.push_back ({ slot, v.samples[(size_t) slot] });
            v.usedSec = std::max (0.0, v.usedSec - oldSec); if (memLoaded) ldIntSec += oldSec; v.nSample--;
        }
        v.samples[(size_t) slot] = std::move (sm);
        v.nSample++; v.usedSec += (double) n / 44100.0; if (memLoaded) ldIntSec = std::max (0.0, ldIntSec - (double) n / 44100.0);
        // display of the take: 516 columns
        waveMin[c].assign (575, 0.f); waveMax[c].assign (575, 0.f);
        for (int i = 0; i < 575; ++i)
        {
            const size_t a = (size_t) i * n / 575, b = std::max (a + 1, (size_t) (i + 1) * n / 575);
            float lo = 1.f, hi = -1.f;
            for (size_t k = a; k < b && k < n; ++k) { lo = std::min (lo, o[c][k]); hi = std::max (hi, o[c][k]); }
            waveMin[c][(size_t) i] = std::max (-1.f, std::min (0.f, lo)); waveMax[c][(size_t) i] = std::min (1.f, std::max (0.f, hi));
        }
    }
    if (quickSamp && quickBack == "PartialQS")                                                     // Quick Sampling: a partial is made from the new sample(s)
    {
        DiskVolume::Partial pa;
        pa.name = base.substr (0, base.find_last_not_of (' ') + 1).substr (0, 16);
        pa.smp[0] = t0;
        if (nch == 2) { pa.smp[1] = t0 + 1; pa.slotPan[0] = -32; pa.slotPan[1] = 32; }
        v.partials.push_back (pa); v.nPartial++;
        lastStore.partialAt = (int) v.partials.size() - 1; curPartial = lastStore.partialAt;
    }
    smpMarks = tk.nMarks;
    {   // Start / End: where the sound begins and ends (silence at the beginning and the end is cut off)
        int a = 0, b = 574; const float th = 0.03f;
        while (a < 574 && std::max (std::fabs (waveMax[0][(size_t) a]), std::fabs (waveMin[0][(size_t) a])) < th) ++a;
        while (b > a && std::max (std::fabs (waveMax[0][(size_t) b]), std::fabs (waveMin[0][(size_t) b])) < th) --b;
        smpSpanA = smpAutoA = a; smpSpanB = smpAutoB = b + 1;
    }
    smpPointSel = 0;
    for (int i = 0; i < 2; ++i) smpMarkX[i] = (i < tk.nMarks && tk.n > 0) ? (int) ((long long) tk.marks[i] * 575 / tk.n) : -1;
    lastStore.valid = true;
    if (onSound) onSound (std::make_shared<const DiskVolume> (v));
}

void Ui::smpApplyPoint()
{
    // options: 1 mark [Start-End] [Start-Mark] [Mark-End]; 2 marks [Start-End] [Start-M1] [M1-M2] [M2-End]
    int xs[4] = { smpAutoA, smpMarkX[0], smpMarkX[1], smpAutoB };
    int a = smpAutoA, b = smpAutoB;
    if (smpMarks == 1)
    {
        if (smpPointSel == 1) b = xs[1]; else if (smpPointSel == 2) { a = xs[1]; }
    }
    else if (smpMarks >= 2)
    {
        if (smpPointSel == 1) b = xs[1]; else if (smpPointSel == 2) { a = xs[1]; b = xs[2]; } else if (smpPointSel == 3) a = xs[2];
    }
    smpSpanA = std::max (0, std::min (a, 574)); smpSpanB = std::max (smpSpanA, std::min (b, 575));
}

void Ui::smpUndo()
{
    if (! lastStore.valid) return;
    lastStore.valid = false;
    auto& v = mem();
    v.samples.resize ((size_t) lastStore.nSamples); v.partials.resize ((size_t) lastStore.nPartials);
    for (auto& r : lastStore.replaced) if (r.first < (int) v.samples.size()) v.samples[(size_t) r.first] = std::move (r.second);
    lastStore.replaced.clear();
    v.nSample = lastStore.nSampleCnt; v.nPartial = lastStore.nPartialCnt;
    v.mem.resize (lastStore.memWords); v.have.resize (lastStore.haveBlocks);
    v.usedSec = lastStore.used; if (memLoaded) ldIntSec = lastStore.ld;
    if (lastStore.partialAt >= 0) curPartial = lastStore.nPartials;
    if (onSound) onSound (std::make_shared<const DiskVolume> (v));
}
}

// ---------------------------------------------------------------------------------------------------- Command > Initialize
// captures 12.12. 14:12 / 14:13 (TG [PfPM]), manual Advanced p.5-2..5-4: TG = type of sound data, list with check marks,
// Time = size in seconds at 44.1 kHz, PG# = program number (Perform / Patch parameters), Int = free internal memory
namespace s760
{
static double secOf (const DiskVolume& v, const std::vector<int>& smps)
{
    std::vector<int> u = smps; std::sort (u.begin(), u.end()); u.erase (std::unique (u.begin(), u.end()), u.end());
    double t = 0; for (int q : u) if (q >= 0 && q < (int) v.samples.size()) t += (double) v.samples[(size_t) q].words / 44100.0;
    return t;
}
static bool blankName (const std::string& n) { for (char c : n) if (c != ' ' && c != 0) return false; return true; }
static void splitName (const std::string& n, std::string& id, std::string& nm)
{
    const auto c = n.find (':');
    if (c != std::string::npos && c <= 3) { id = n.substr (0, c); nm = n.substr (c + 1); } else { id.clear(); nm = n; }
}

int Ui::initCount() const
{
    static const int n[8] = { 1, 64, 128, 255, 512, 255, 128, 64 };      // manual: 64 Performances, 128 Patches, 255 Partials, 512 Samples
    return n[std::max (0, std::min (7, initTg))];
}

Ui::InitRow Ui::initRow (int i) const
{
    InitRow r; r.pg = i + 1;
    if (! (memLoaded || floppy.ok) || floppy.volumes.empty()) return r;
    const DiskVolume& v = mem();
    auto partialSmps = [&] (int p, std::vector<int>& out) { if (p >= 0 && p < (int) v.partials.size()) for (int k = 0; k < 4; ++k) if (v.partials[(size_t) p].smp[k] >= 0) out.push_back (v.partials[(size_t) p].smp[k]); };
    auto patchSmps = [&] (int p, std::vector<int>& out) { if (p >= 0 && p < (int) v.patchKey.size()) for (int k : v.patchKey[(size_t) p]) partialSmps (k, out); };
    std::vector<int> sm;
    switch (initTg)
    {
        case 0: if (i == 0) { r.named = ! (v.id.empty() && v.name.empty()) || ! v.samples.empty(); r.id = v.id; r.name = v.name; r.sec = v.usedSec; } break;
        case 1: case 7:
            if (i < (int) v.perfNames.size() && ! blankName (v.perfNames[(size_t) i])) { r.named = true; splitName (v.perfNames[(size_t) i], r.id, r.name);
                if (i < (int) v.perfMaps.size()) for (int p = 0; p < 16; ++p) patchSmps (v.perfMaps[(size_t) i].patch[p], sm); r.sec = secOf (v, sm); }
            break;
        case 2: case 6:
            if (i < (int) v.patchNames.size() && ! blankName (v.patchNames[(size_t) i])) { r.named = true; splitName (v.patchNames[(size_t) i], r.id, r.name); patchSmps (i, sm); r.sec = secOf (v, sm);
                if (i < (int) v.patchPc.size()) r.pg = v.patchPc[(size_t) i] + 1; }       // GUESS 12.12.: program number stored 0-based
            break;
        case 3: case 5:
            if (i < (int) v.partials.size() && ! blankName (v.partials[(size_t) i].name)) { r.named = true; splitName (v.partials[(size_t) i].name, r.id, r.name); partialSmps (i, sm); r.sec = secOf (v, sm); }
            break;
        case 4:
            if (slotFilled (i) && ! blankName (v.samples[(size_t) i].name)) { r.named = true; splitName (v.samples[(size_t) i].name, r.id, r.name); r.sec = (double) v.samples[(size_t) i].words / 44100.0; }
            break;
        default: break;
    }
    return r;
}

void Ui::initRecalc()
{
    DiskVolume& v = mem(); double t = 0;
    for (const auto& q : v.samples) t += (double) q.words / 44100.0;
    v.usedSec = t; ldIntSec = std::max (0.0, 363.8 - t);
}

void Ui::initExec()
{
    if ((! memLoaded && ! floppy.ok) || floppy.volumes.empty()) return;
    if (! memLoaded) { memVol = floppy.volumes[0]; memLoaded = true; }                            // the internal memory is what gets initialized
    std::vector<int> rows; for (int k = 0; k < initCount(); ++k) if (initMarks[(size_t) k]) rows.push_back (k);
    if (rows.empty() && initRow (initCur).named) rows.push_back (initCur);                         // manual: no mark -> the sound at the cursor
    if (rows.empty()) return;
    DiskVolume& v = mem(); const std::string sp (16, ' ');                                          // manual: the name of an initialized sound consists of spaces
    for (int i : rows)
    {
        switch (initTg)
        {
            case 0: { const auto keep = v.keyOnMode; v = DiskVolume(); v.keyOnMode = keep; break; }    // Volume: the whole internal memory
            case 1: case 7:
                if (i < (int) v.perfNames.size()) v.perfNames[(size_t) i] = sp;
                if (i < (int) v.perfMaps.size()) for (int p = 0; p < 16; ++p) { v.perfMaps[(size_t) i].patch[p] = -1; v.perfMaps[(size_t) i].chan[p] = p + 1; v.perfMaps[(size_t) i].level[p] = 127; }   // Patch Select off: no sound (manual)
                break;
            case 2: case 6:
                if (i < (int) v.patchNames.size()) v.patchNames[(size_t) i] = sp;
                if (i < (int) v.patchInfo.size()) v.patchInfo[(size_t) i] = DiskVolume::PatchInfo();
                if (i < (int) v.patchKey.size()) v.patchKey[(size_t) i].fill (-1);                     // Partial Select off
                if (i < (int) v.patchPc.size()) v.patchPc[(size_t) i] = i;                             // program number = list number (manual)
                break;
            case 3: case 5:
                if (i < (int) v.partials.size()) { v.partials[(size_t) i] = DiskVolume::Partial(); v.partials[(size_t) i].name = sp; }   // Sample Select off
                break;
            case 4:
                if (i < (int) v.samples.size()) { auto& q = v.samples[(size_t) i]; q = DiskVolume::Smp(); q.name = sp; }
                break;
            default: break;
        }
    }
    initMarks.reset(); initRecalc();
    if (initTg == 0 || initTg == 1 || initTg == 7) { const bool cur = initTg == 0 || std::find (rows.begin(), rows.end(), curPerf) != rows.end(); if (cur) for (int p = 0; p < 16; ++p) { part[p] = PartSt(); part[p].ch = p + 1; } }
    if (onSound) onSound (std::make_shared<const DiskVolume> (v));
    sendAllParts(); publishParts();
}


// ---- Command dialogs of the Patch / Partial / Sample modes (manual Adv. 5-8 / 5-9). Window and buttons like Initialize (captures 12.12. 14:12); layout GUESS.
// Buttons in the bottom row (y 173-186): 0 / 1 / 2 at x 122 / 250 / 394 (as Initialize).
static const int kCmdBx[3] = { 122, 250, 394 }, kCmdBw[3] = { 108, 124, 124 };
static int cmdBtnAt (int x, int y) { if (y < 173 || y >= 187) return -1; for (int b = 0; b < 3; ++b) if (x >= kCmdBx[b] && x < kCmdBx[b] + kCmdBw[b]) return b; return -1; }

const Ui::Tpl* Ui::tplPreset()
{
    // manual Advanced 7-21 "Template Preset List" (scan rolands-760ownersmanual_0202, 15.12.); names as on the screen (photo 15.12. 15:03)
    //                     mode cut res cKF kfPt crv cS  dep eV eP tV  tK rV  T1  L1   T2  L2   T3  L3   T4  L4
    static const Tpl p[10] = {
        { "Organ",            { -1, 70, 20, 0, 60, 2, 0, 63, 0, 0,  0,  0, 0,  0, 127,  0, 127,  0, 127,  0, 0 }, { 2, 0, 0, 60,  0,  0, 0,  0, 127,  0, 127,  0, 127,  0, 0 }, true },
        { "Piano",            { -1, 70, 20, 0, 60, 2, 0, 63, 0, 0,  0, 10, 0,  0, 127, 10,  80, 75,   0, 10, 0 }, { 2, 0, 0, 60,  0, 10, 0,  0, 127, 10,  80, 75,   0, 10, 0 }, true },
        { "Brass / Wind",     { -1, 70, 20, 0, 60, 2, 0, 63, 0, 0,  0,  0, 0,  6,  80,  6, 127, 20, 110, 10, 0 }, { 2, 0, 0, 60,  0,  0, 0,  6,  80,  6, 127, 20, 110, 10, 0 }, true },
        { "Compress",         { -1, 70, 20, 0, 60, 2, 0, 63, 0, 0,  0,  0, 0,  0, 127,  0, 127,  5,  48, 10, 0 }, { 2, 0, 0, 60,  0,  0, 0,  0, 127,  0, 127,  5,  48, 10, 0 }, true },
        { "Percussion Long",  { -1, 70, 20, 0, 60, 2, 0, 63, 0, 0,  0,  0, 0,  0, 127,  0, 127, 90,   0, 90, 0 }, { 2, 0, 0, 60,  0,  0, 0,  0, 127,  0, 127, 90,   0, 90, 0 }, true },
        { "Percussion Short", { -1, 70, 20, 0, 60, 2, 0, 63, 0, 0,  0,  0, 0,  0, 127,  0, 127, 30,   0, 30, 0 }, { 2, 0, 0, 60,  0,  0, 0,  0, 127,  0, 127, 30,   0, 30, 0 }, true },
        { "Velocity Strings", { -1, 70, 20, 0, 60, 2, 0, 63, 0, 0, 60,  0, 0, 40, 127,  0, 127,  0, 127, 40, 0 }, { 2, 0, 0, 60, 60,  0, 0, 40, 127,  0, 127,  0, 127, 40, 0 }, true },
        { "Velocity Perc.",   { -1, 70, 20, 0, 60, 2, 0, 63, 0, 0, 63,  0, 0, 15, 127,  0, 127, 40,   0, 40, 0 }, { 2, 0, 0, 60, 63,  0, 0, 15, 127,  0, 127, 40,   0, 40, 0 }, true },
        { "TVF Sweep Up/Dwn", {  0, 50, 20, 0, 60, 2, 0, 63, 0, 0,  0,  0, 0, 64, 127,  0, 127, 80,   0, 40, 0 }, { 2, 0, 0, 60,  0,  0, 0,  0, 127,  0, 127,  0, 127, 40, 0 }, true },
        { "TVF Sweep Down",   {  0, 50, 20, 0, 60, 2, 0, 63, 0, 0,  0,  0, 0,  0, 127,  0, 127, 80,   0, 40, 0 }, { 2, 0, 0, 60,  0,  0, 0,  0, 127,  0, 127,  0, 127, 40, 0 }, true } };
    return p;
}

Ui::Tpl Ui::tplOf (const DiskVolume::Partial& pa)                                               // the TVF / TVA rows of the table taken from a partial (User Set)
{
    Tpl t; t.used = true; t.name = pa.name;
    const int f[21] = { pa.tvfMode, pa.tvfCut, pa.tvfRes, pa.tvfCutKF, pa.tvfKfPt, pa.tvfCurve, pa.tvfCurveSens, pa.tvfDepth, pa.tvfVel, pa.tvfPitch, pa.tvfTimeVel, pa.tvfKeyF, pa.tvfRVel,
                        pa.tvfT[0], pa.tvfL[1], pa.tvfT[1], pa.tvfL[2], pa.tvfT[2], pa.tvfL[3], pa.tvfT[3], pa.tvfL[0] };
    const int a[15] = { pa.tvaCurve, pa.tvaCurveSens, pa.tvaLevelKF, pa.tvaKfPt, pa.tvaTimeVel, pa.tvaKeyF, pa.tvaRVel,
                        pa.tvaT[0], pa.tvaL[1], pa.tvaT[1], pa.tvaL[2], pa.tvaT[2], pa.tvaL[3], pa.tvaT[3], pa.tvaL[0] };
    std::copy (f, f + 21, t.tvf); std::copy (a, a + 15, t.tva);
    return t;
}

void Ui::tplPut (const Tpl& t, DiskVolume::Partial& pa)                                         // Level 0,4 = L[0] (MIDI Implementation Table 4), Level 1-3 = L[1-3]
{
    const int* f = t.tvf; const int* a = t.tva;
    pa.tvfMode = f[0]; pa.tvfCut = f[1]; pa.tvfRes = f[2]; pa.tvfCutKF = f[3]; pa.tvfKfPt = f[4]; pa.tvfCurve = f[5]; pa.tvfCurveSens = f[6]; pa.tvfDepth = f[7];
    pa.tvfVel = f[8]; pa.tvfPitch = f[9]; pa.tvfTimeVel = f[10]; pa.tvfKeyF = f[11]; pa.tvfRVel = f[12];
    for (int k = 0; k < 4; ++k) pa.tvfT[k] = f[13 + 2 * k];
    pa.tvfL[1] = f[14]; pa.tvfL[2] = f[16]; pa.tvfL[3] = f[18]; pa.tvfL[0] = f[20];
    pa.tvaCurve = a[0]; pa.tvaCurveSens = a[1]; pa.tvaLevelKF = a[2]; pa.tvaKfPt = a[3]; pa.tvaTimeVel = a[4]; pa.tvaKeyF = a[5]; pa.tvaRVel = a[6];
    for (int k = 0; k < 4; ++k) pa.tvaT[k] = a[7 + 2 * k];
    pa.tvaL[1] = a[8]; pa.tvaL[2] = a[10]; pa.tvaL[3] = a[12]; pa.tvaL[0] = a[14];
}

void Ui::drawCmd (Screen& s) const
{
    if (cmdKind == 2 || cmdKind == 3) { drawCmdWide (s); return; }
    if (cmdKind == 1) { drawRenameAsk (s); return; }
    s.cellFill (4, 3, 34, 21, Blue);
    s.fill (64, 40, 525, 159, Black);
    s.fill (56, 36, 528, 160, Black); s.fill (58, 37, 524, 158, Cyan); s.fill (62, 39, 516, 154, Black); s.fill (64, 40, 512, 152, Blue);
    s.cellFill (5, 4, 32, 1, Cyan);
    const auto& v = mem();
    const int hb = cmdBtnAt (mx, my);
    auto btns = [&] (const std::string& a, const std::string& b, const std::string& c)
    {
        const std::string lb[3] = { a, b, c };
        for (int k = 0; k < 3; ++k)
        {
            if (lb[k].empty()) continue;
            const bool hv = hb == k;
            s.frame (kCmdBx[k], 173, kCmdBw[k], 14, Cyan);
            if (hv) s.fill (kCmdBx[k] + 6, 176, kCmdBw[k] - 12, 8, Cyan);
            s.textPx (kCmdBx[k] + (kCmdBw[k] - (int) lb[k].size() * kCellW) / 2, 176, lb[k], hv ? Blue : Cyan, kCellW);
        }
    };
    auto smpLine = [&] (int row, const char* lb, int idx, bool hot)
    {
        if (hot) s.cellFill (row, 5, 30, 1, White);
        s.text (row, 5, lb, hot ? Blue : Yellow);
        const std::string nm = idx >= 0 && idx < (int) v.samples.size() ? v.samples[(size_t) idx].name : std::string ("------Off-------");
        char num[8]; std::snprintf (num, sizeof num, "%3d", idx + 1);
        s.text (row, 14, std::string ("[") + num + "]" + nm.substr (0, 16), hot ? Blue : White);
    };
    if (cmdKind == 1)                                                                            // Rename Partials (Adv. 5-7): confirmation over the Command menu (photos 15.12. 16:14)
    {
        // here only the confirmation is drawn: the page and the Command menu behind it come from drawRenameAsk
    }
    else if (cmdKind == 2)                                                                       // Template (Adv. 5-8)
    {
        s.text (5, 5, "Template", Black); s.text (5, 14, cmdUser ? "[User Set]" : "[Preset]", Black);
        for (int i = 0; i < 10; ++i)
        {
            const int r = 7 + i; const bool hot = hoverIdx == i;
            const Tpl& t = cmdUser ? tplUser[i] : tplPreset()[i];
            if (hot) s.cellFill (r, 5, 22, 1, White);
            char num[8]; std::snprintf (num, sizeof num, "%02d", i + 1);
            s.text (r, 5, num, hot ? Blue : White); s.text (r, 8, t.used ? t.name.substr (0, 16) : std::string ("----------------"), hot ? Blue : White);
            if (cmdUser) { const bool hs = hoverIdx == 20 + i; if (hs) s.cellFill (r, 28, 6, 1, White); s.text (r, 28, "\x91[Set]", hs ? Blue : Cyan); }   // manual: the left arrow of [Set] registers
        }
        if (! cmdMsg.empty()) s.text (19, 6, cmdMsg, Red);
        btns (cmdUser ? "Preset" : "User", "", "Exit");
    }
    else if (cmdKind == 3)                                                                       // Set Stereo/Mono (Adv. 5-9)
    {
        s.text (5, 5, "Set Stereo/Mono", Black);
        smpLine (8, "Source1", cmdSrc1, hoverIdx == 0 && ! cmdAsk);
        smpLine (10, "Source2", cmdSrc2, hoverIdx == 1 && ! cmdAsk);
        if (cmdAsk) { s.text (14, 12, cmdAsk == 1 ? "Set Mono ?" : "Set Stereo ?", Yellow); s.text (15, 12, "Are you sure ?", Yellow); }
        if (! cmdMsg.empty()) s.text (17, 6, cmdMsg, Red);
        if (cmdAsk) btns ("Yes", "", "No"); else btns ("Mono", "Exit", "Stereo");
    }
}

// Rename Partials confirmation (photos 15.12. 16:14): the Command menu stays behind (no hover), window x 120-519 / y 44-155 like the
// other confirmations: white frame, checkerboard inside, white title row "Confirmation", yellow bar "[ Rename Partials ]", Yes / No
void Ui::drawRenameAsk (Screen& s) const
{
    {   // the Command menu of Patch mode behind it
        const auto& m = menuOf (6);
        const int x = m.col * kCellW - 8, w = m.cols * kCellW + 16, y = 36, h = menuRows ((int) m.items.size()) * kCellH + 8;
        s.fill (x + 8, y + 4, w, h, Black);
        s.fill (x, y, w, h, Black); s.fill (x + 2, y + 1, w - 4, h - 2, White); s.fill (x + 6, y + 3, w - 12, h - 6, Black); s.fill (x + 8, y + 4, w - 16, h - 8, Blue);
        const int tr = (y + 4) / kCellH;
        s.fill (x + 8, tr * kCellH, w - 16, kCellH, Red); s.text (tr, m.col + 1, m.title, Black);
        for (size_t i = 0; i < m.items.size(); ++i) s.text (tr + 2 + rowStep ((int) m.items.size()) * (int) i, m.col + 1, m.items[i].first, White);
    }
    int x, y, w, h; menuRect (x, y, w, h);
    blankCells (s, x, y, w, h);
    s.fill (x + 8, y + 4, w, h, Black);
    s.fill (x, y, w, h, Black); s.fill (x + 2, y + 1, w - 4, h - 2, White); s.fill (x + 6, y + 3, w - 12, h - 6, Black);
    s.dither (x + 8, y + 4, w - 16, h - 8, Black, Blue);
    s.fill (x + 8, 6 * kCellH, w - 16, kCellH, White); s.text (6, 9, "Confirmation", Black);
    s.cellFill (8, 10, 19, 1, Yellow); s.text (8, 10, "[ Rename Partials ]", Black);
    const auto& v = mem();
    const int pi = std::max (0, std::min ((int) v.patchNames.size() - 1, curPatch));
    std::string nm = pi < (int) v.patchNames.size() ? v.patchNames[(size_t) pi] : std::string(); nm.resize (14, ' ');
    s.text (10, 11, "Set the Same Name", White); s.text (11, 13, "as This Patch", White);
    s.text (12, 11, "[" + nm + "??]", Cyan);                                                     // photo: "[MLT:Rc Tn SAX ??]" - 14 characters of the name + "??" (= AA, AB, ... per partial, photos 16:27/16:28)
    s.text (13, 10, "to all the Partials", White); s.text (14, 14, "used in it.", White);
    s.text (15, 13, "Are you sure ?", Yellow);
    const int hb = rnBtnAt (mx, my);
    static const char* lb[3] = { "Yes", "", "No" };
    for (int k = 0; k < 3; k += 2)
    {
        const bool hot = hb == k; const int len = (int) std::string (lb[k]).size();
        s.frame (kRnBx[k], kRnBy, kRnBw[k], 14, Cyan); if (hot) s.fill (kRnBx[k] + 6, kRnBy + 3, kRnBw[k] - 12, 8, Cyan);
        s.textPx (kRnBx[k] + (kRnBw[k] - len * kCellW) / 2, kRnBy + 3, lb[k], hot ? Magenta : Cyan, kCellW);
        if (hot) ditherText (s, kRnBx[k], kRnBy, kRnBw[k], 14);
    }
}

// Template / Set Stereo (photos 15.12. 15:03 / 15:04): window x 8-631, white frame 4 px (2 rows), black inner line, cyan title bar,
// black shadow 8 px right / 4 rows below (as the other dialogs). The page stays visible around it.
void Ui::drawCmdWide (Screen& s) const
{
    int x, y, w, h; menuRect (x, y, w, h);
    s.fill (x + 8, y + 4, w, h, Black);
    s.fill (x, y, w, h, Black); s.fill (x + 2, y + 1, w - 4, h - 2, White); s.fill (x + 6, y + 3, w - 12, h - 6, Black); s.fill (x + 8, y + 4, w - 16, h - 8, Blue);
    s.fill (16, 64, 606, 8, Cyan);
    const auto& v = mem();
    if (cmdKind == 2)
    {
        s.text (8, 2, "Partial Template", Black);
        s.text (10, 2, "<Preset>", Yellow); s.text (10, 19, "<User Set>", Yellow); s.text (10, 34, "[Set]", Cyan);
        for (int i = 0; i < 10; ++i)
        {
            const int r = 11 + i;
            const bool hp = hoverIdx == i, hu = hoverIdx == 10 + i, ha = hoverIdx == 20 + i;
            if (hp) s.cellFill (r, 2, 16, 1, White);                                                   // photo: white bar x 32-287 (16 cells), blue text
            s.text (r, 2, tplPreset()[i].name, hp ? Blue : White);
            if (hu) s.cellFill (r, 19, 16, 1, White);                                                  // photo 16:34: white bar cols 19-34, blue text
            s.text (r, 19, tplUser[i].used ? (tplUser[i].name + std::string (16, ' ')).substr (0, 16) : std::string ("---- empty -----"), hu ? Blue : White);   // photo: 4 dashes, empty, 5 dashes (16 cells)
            if (ha) s.cellFill (r, 35, 3, 1, White);                                                   // photo 16:34: white bar x 560-607 behind the arrow
            s.text (r, 36, "\x91", ha ? Blue : Cyan);                                                   // left arrow of [Set] (manual: registers the User Set)
        }
    }
    else
    {
        s.text (8, 2, "Sample Set stereo/mono", Black);
        auto line = [&] (int row, const char* lb, int idx, bool hot)
        {
            if (hot) s.cellFill (row, 10, 21, 1, White);                                             // photo 16:48: white bar over "[ 25]" + name (cols 10-30), blue text
            s.text (row, 1, "\004", Cyan); s.text (row, 2, lb, Yellow);
            const bool ok = slotFilled (idx);
            char num[8]; std::snprintf (num, sizeof num, "%3d", idx + 1);
            std::string nm;
            if (ok) nm = (v.samples[(size_t) idx].name + std::string (16, ' ')).substr (0, 16);
            else { const std::string no = std::to_string (idx + 1); nm = "-  :" + std::string (12 - no.size(), ' ') + no; }      // empty number (photo 17:00): "-  :          35"
            s.text (row, 10, std::string ("[") + num + "]" + nm, hot ? Blue : White);
            s.field (row, 33, 6, ok ? timeStr (v.samples[(size_t) idx].blocks * 0.1) + "sec" : std::string ("0,0sec"), Cyan, -1, Align::Right);   // photo "0,4sec" ends at x 607
        };
        line (10, "Source1", cmdSrc1, hoverIdx == 0 && ! cmdAsk);
        line (12, "Source2", cmdSrc2, hoverIdx == 1 && ! cmdAsk);
        if (! cmdAsk && (hoverIdx == 40 || hoverIdx == 41)) symbolHoverAt (s, kCellW, (hoverIdx == 40 ? 10 : 12) * kCellH);   // photo 16:57
        const int hb = cmdAsk ? -1 : stBtnAt (mx, my);
        const std::string lb[3] = { "Mono", "", "Stereo" };
        for (int k = 0; k < 3; k += 2)
        {
            s.frame (kStBx[k], kStBy, kStBw, 14, Cyan);
            if (hb == k) s.fill (kStBx[k] + 6, kStBy + 3, kStBw - 12, 8, Cyan);
            s.textPx (kStBx[k] + (kStBw - (int) lb[k].size() * kCellW) / 2, kStBy + 3, lb[k], hb == k ? Blue : Cyan, kCellW);
        }
        if (! cmdMsg.empty())                                                                          // photo/user 16:51: "!!Complete" in the black message line; errors there too (GUESS)
        { s.cellFill (2, 0, 40, 1, Black); s.textPx (26, 16, "!!", Yellow, 8); s.text (2, 3, cmdMsg, Yellow); }
        if (cmdAsk)                                                                                    // Confirmation (photos 16:49): x 88-535, y 52-147, checkerboard, Source = Source1, [Set Mono] red
        {
            const int T = 7, b0 = 6, b1 = 32, bottom = 148;
            const int x = b0 * kCellW - 8, w = (b1 - b0 + 1) * kCellW + 16, y = T * kCellH - 4, h = bottom - y;
            blankCells (s, x, y, w, h);
            s.fill (x + 8, y + 4, w, h, Black);
            s.fill (x, y, w, h, Black); s.fill (x + 2, y + 1, w - 4, h - 2, White); s.fill (x + 6, y + 3, w - 12, h - 6, Black);
            s.dither (x + 8, y + 4, w - 16, h - 8, Black, Blue);
            s.fill (x + 8, T * kCellH, w - 16, kCellH, White); s.text (T, b0 + 1, "Confirmation", Black);
            const std::string nm = cmdSrc1 >= 0 && cmdSrc1 < (int) v.samples.size() ? (v.samples[(size_t) cmdSrc1].name + std::string (16, ' ')).substr (0, 16) : std::string (16, ' ');
            s.text (9, 7, "Source", Yellow); s.cellFill (9, 14, 18, 1, Cyan); s.text (9, 14, "[" + nm + "]", Blue);
            if (cmdAsk == 1) s.text (12, 14, "[Set Mono]", Red); else s.text (12, 13, "[Set Stereo]", Red);     // "[Set Stereo]": text/place GUESS (centred like [Set Mono])
            s.text (13, 12, "Are you sure ?", Yellow);
            const int qb = sqBtnAt (mx, my);
            static const char* ql[3] = { "Yes", "", "No" };
            for (int k = 0; k < 3; k += 2)
            {
                const bool hot = qb == k; const int len = (int) std::string (ql[k]).size();
                s.frame (kSqBx[k], kSqBy, kSqBw[k], 14, Cyan); if (hot) s.fill (kSqBx[k] + 6, kSqBy + 3, kSqBw[k] - 12, 8, Cyan);
                s.textPx (kSqBx[k] + (kSqBw[k] - len * kCellW) / 2, kSqBy + 3, ql[k], hot ? Magenta : Cyan, kCellW);
                if (hot) ditherText (s, kSqBx[k], kSqBy, kSqBw[k], 14);
            }
        }
    }
}

bool Ui::cmdClick (int x, int y, int dir)
{
    auto& v = mem();
    const int b = cmdBtnAt (x, y);
    auto close = [&] { overlay = Overlay::None; hoverIdx = -1; cmdKind = 0; cmdAsk = 0; cmdMsg.clear(); };
    if (dir > 0)                                                                                 // user 17:03: a right click OUTSIDE the window closes it; inside only the fields use it
    {
        int wx, wy, ww, wh; menuRect (wx, wy, ww, wh);
        if (cmdKind == 3 && cmdAsk) { if (x < 88 || x >= 536 || y < 52 || y >= 148) cmdAsk = 0; return true; }      // outside the confirmation = No (GUESS)
        if (x < wx || x >= wx + ww || y < wy || y >= wy + wh) { close(); return true; }
        const int r = y / kCellH;
        if (! (cmdKind == 3 && (r == 10 || r == 12) && ((x >= 10 * kCellW && x < 31 * kCellW) || (x >= kCellW && x < 2 * kCellW)))) return true;   // Source1/2 = Inc, file symbol = Name
    }
    if (cmdKind == 1)
    {
        const int rb = rnBtnAt (x, y);
        if (rb == 0 && dir <= 0) { cmdApply(); close(); }
        else if (rb == 2) close();                                                              // No (a right click outside: above)
        return true;
    }
    if (cmdKind == 2)
    {
        const int r = y / kCellH - 11;
        if (r < 0 || r >= 10 || dir > 0) return true;
        if (x >= 35 * kCellW && x < 38 * kCellW)                                                 // left arrow of [Set]: the TVF / TVA of the current partial become this User Set (name of the partial)
        {
            if (v.partials.empty()) return true;
            const auto& pa = v.partials[(size_t) std::max (0, std::min ((int) v.partials.size() - 1, curPartial))];
            tplUser[r] = tplOf (pa); close();                                                    // user 16:41: a click on the arrow closes the window (registering: manual Adv. 5-8)
            return true;
        }
        if (x >= 2 * kCellW && x < 18 * kCellW) { cmdUser = false; cmdSel = r; cmdApply(); close(); }      // Preset: applied, the window closes (user 16:35)
        else if (x >= 19 * kCellW && x < 35 * kCellW && tplUser[r].used) { cmdUser = true; cmdSel = r; cmdApply(); close(); }   // User Set: the same (GUESS)
        return true;
    }
    if (cmdKind == 3)
    {
        const int b = stBtnAt (x, y);
        if (cmdAsk)
        {
            const int qb = sqBtnAt (x, y);
            if (qb == 0 && dir <= 0) { cmdApply(); cmdAsk = 0; cmdMs = 0; }                                 // "!!Complete" stays, the window stays open (photo 16:50)
            else if (qb == 2 || dir > 0) cmdAsk = 0;
            return true;
        }
        cmdMsg.clear();
        const int n = (int) v.samples.size();
        const int r = y / kCellH;
        if ((r == 10 || r == 12) && x >= kCellW && x < 2 * kCellW && dir <= 0) { smpFor = r == 10 ? 30 : 31; selSample = true; selTop = 0; selCur = -1; return true; }   // file symbol: Select Sample (photo 16:55)
        if ((r == 10 || r == 12) && x >= kCellW && x < 2 * kCellW && dir > 0)                      // right button: Name of that sample (like the sample symbol of the pages)
        {
            const int q = r == 10 ? cmdSrc1 : cmdSrc2; if (q < 0 || q >= n) return true;
            patNameIdx = 30000 + q; std::string nm = v.samples[(size_t) q].name; while (! nm.empty() && nm.back() == ' ') nm.pop_back();
            asciiBuf = nm; asciiOw = true; asciiCur = std::min (15, (int) nm.size()); ascii = true; return true;
        }
        if ((r == 10 || r == 12) && x >= 10 * kCellW && x < 31 * kCellW && n > 0)            // Source1 / Source2 ("[ nn]name", photo 16:48): left Dec, right Inc
        {
            int& q = r == 10 ? cmdSrc1 : cmdSrc2;
            q = (q + (dir > 0 ? 1 : n - 1)) % n; cmdMsg.clear(); return true;
        }
        if (b == 0 && dir <= 0) { cmdMsg.clear(); if (smtIsPair (cmdSrc1) || smtIsPair (cmdSrc1 - 1) || [&] { std::string t = v.samples[(size_t) std::max (0, std::min (n - 1, cmdSrc1))].name; while (! t.empty() && t.back() == ' ') t.pop_back();
                                                                                  return t.size() > 2 && (t[t.size() - 2] == '-' || t[t.size() - 2] == '\x7f') && (t.back() == 'L' || t.back() == 'R'); } ()) cmdAsk = 1; else cmdMsg = "Not Stereo Sample"; return true; }   // F1 Mono: Source1 must be stereo (manual)
        if (b == 2 && dir <= 0)                                                                  // F3 Stereo: two different mono samples of the same size (manual)
        {
            cmdMsg.clear();
            if (cmdSrc1 == cmdSrc2) cmdMsg = "Same Sample";
            else if (cmdSrc1 < 0 || cmdSrc2 < 0 || cmdSrc1 >= n || cmdSrc2 >= n || v.samples[(size_t) cmdSrc1].pcm.size() != v.samples[(size_t) cmdSrc2].pcm.size()) cmdMsg = "Size Mismatch";
            else cmdAsk = 2;
            return true;
        }
        if (dir > 0 && b < 0) close();
        return true;
    }
    close(); return true;
}

void Ui::cmdApply()
{
    if (! memLoaded) { if (floppy.volumes.empty()) return; memVol = floppy.volumes[0]; memLoaded = true; }
    auto& v = memVol;
    auto tr = [] (std::string s) { while (! s.empty() && s.back() == ' ') s.pop_back(); return s; };
    if (cmdKind == 1)                                                                            // every partial used by the patch gets the patch name
    {
        const int pi = std::max (0, std::min ((int) v.patchNames.size() - 1, curPatch));
        if (pi < 0 || pi >= (int) v.patchKey.size()) return;
        // photos 15.12. 16:27 / 16:28: "MLT:Rc Tn SAX" -> partials 1-5 become "MLT:Rc Tn SAX AA" .. "AE": 14 characters of the patch name + AA, AB, ...
        // (order = ascending partial number, after AZ comes BA: GUESS)
        std::string nm = v.patchNames[(size_t) pi]; nm.resize (14, ' ');
        std::vector<int> used; for (auto k : v.patchKey[(size_t) pi]) if (k >= 0 && k < (int) v.partials.size()) used.push_back (k);
        std::sort (used.begin(), used.end()); used.erase (std::unique (used.begin(), used.end()), used.end());
        for (size_t n = 0; n < used.size(); ++n) { std::string q = nm; q += (char) ('A' + (n / 26) % 26); q += (char) ('A' + n % 26); v.partials[(size_t) used[n]].name = q; }
    }
    else if (cmdKind == 2 && cmdSel >= 0 && cmdSel < 10 && ! v.partials.empty())                // the template's TVF / TVA values go to the current partial
    {
        const Tpl& t = cmdUser ? tplUser[cmdSel] : tplPreset()[cmdSel];
        if (! t.used) return;
        auto& pa = v.partials[(size_t) std::max (0, std::min ((int) v.partials.size() - 1, curPartial))];
        tplPut (t, pa);
        cmdMsg = "Complete";
    }
    else if (cmdKind == 3 && cmdAsk == 1)                                                        // Set Mono: -L / -R are erased from the pair
    {
        { std::string nm = tr (v.samples[(size_t) cmdSrc1].name); if (nm.size() >= 2) nm.resize (nm.size() - 2); nm.resize (16, ' '); v.samples[(size_t) cmdSrc1].name = nm; }   // photo 16:50: only Source1 (Source2 keeps "-L")
        cmdMsg = "Complete";
    }
    else if (cmdKind == 3 && cmdAsk == 2)                                                        // Set Stereo: -L / -R are added (the name keeps 14 characters)
    {
        auto put = [&] (int k, const char* suf) { std::string nm = tr (v.samples[(size_t) k].name); if (nm.size() > 14) nm.resize (14); nm += suf; nm.resize (16, ' '); v.samples[(size_t) k].name = nm; };
        put (cmdSrc1, "\x7fL"); put (cmdSrc2, "\x7fR");                                         // the stereo mark of the disk data (0x7f + L/R)
        cmdMsg = "Complete";
    }
    if (onSound) onSound (std::make_shared<const DiskVolume> (v));
}

void Ui::drawInit (Screen& s) const
{
    // frame like Select Sample (sides black 2 / cyan 4 / black 2, top + bottom black 1 / cyan 2 / black 1, shadow 8 right / 4 below), x 56-583, y 36-195
    s.cellFill (4, 3, 34, 21, Blue);
    s.fill (64, 40, 525, 159, Black);
    s.fill (56, 36, 528, 160, Black); s.fill (58, 37, 524, 158, Cyan); s.fill (62, 39, 516, 154, Black); s.fill (64, 40, 512, 152, Blue);
    s.cellFill (5, 4, 32, 1, Cyan); s.text (5, 5, initCmd == 1 ? "Copy" : initCmd == 2 ? "Delete" : "Initialize", Black);      // Copy / Delete: same list (manual Adv. 5-2), title GUESS
    { const bool h = hoverIdx == 110 && ! initVolInfo; std::string tg = std::string ("TG[") + kTgCode[initTg] + "]";
      if (h) s.cellFill (6, 5, (int) tg.size(), 1, Yellow); s.text (6, 5, tg, h ? Blue : Yellow); }                       // GUESS 12.12.: hover of TG (yellow bar, blue text)
    { char b[32]; std::snprintf (b, sizeof b, "%.1fsec", std::max (0.0, memLoaded ? ldIntSec : 363.8 - (floppy.ok && ! floppy.volumes.empty() ? mem().usedSec : 0.0))); for (char* q = b; *q; ++q) if (*q == '.') *q = ',';
      s.text (6, 24, "Int:", Cyan); s.field (6, 28, 8, b, Cyan, -1, Align::Right); }
    s.cellFill (7, 4, 32, 1, Yellow); s.text (7, 5, "No.", Blue); s.text (7, 14, "Name", Blue); s.text (7, 27, "Time", Blue); s.text (7, 32, "PG#", Blue);
    const bool pgCol = initTg == 6 || initTg == 7;
    for (int r = 0; r < 13; ++r)
    {
        const int i = initTop + r; if (i >= initCount()) break;
        const auto e = initRow (i); const int row = 8 + r;
        const bool hv = hoverIdx == r && ! initVolInfo;
        const Col c = White;
        if (hv) s.cellFill (row, 4, 32, 1, White);                                                                        // GUESS 12.12.: mouse over a row (white bar, blue text, like the other lists)
        const Col tc = hv ? Blue : c;
        s.field (row, 5, 3, std::to_string (i + 1), tc, -1, Align::Right);
        for (int k = 0; k < 2; ++k) { s.fill (136, row * kCellH + 1 + 4 * k, 4, 3, tc); s.fill (216, row * kCellH + 1 + 4 * k, 4, 3, tc); }      // dotted separators (as on Select Sample)
        if (initMarks[(size_t) i]) s.text (row, 9, "\x90", tc);                                                          // check mark
        char t[16]; std::snprintf (t, sizeof t, "%.1f", e.named ? std::floor (e.sec * 10.0 + 1e-6) / 10.0 : 0.0); for (char* q = t; *q; ++q) if (*q == '.') *q = ',';
        if (e.named) { s.text (row, 10, e.id.substr (0, 3), tc); s.text (row, 14, e.name.substr (0, 16), tc); }
        else { s.text (row, 10, "-", tc); s.field (row, 23, 3, std::to_string (i + 1), tc, -1, Align::Right); }          // empty entry: "-", its number (capture)
        s.field (row, 27, 4, t, tc, -1, Align::Right);
        if (pgCol || true) s.field (row, 33, 3, std::to_string (e.pg), tc, -1, Align::Right);
    }
    {   // buttons (capture: cyan frame, cyan text; mouse over = filled cyan, blue text)
        bool any = false; for (int k = 0; k < initCount(); ++k) any |= initMarks[(size_t) k];
        struct B { int x, w, id; };
        const B bt[3] = { { 122, 108, 100 }, { 250, 124, 101 }, { 394, 124, 102 } };
        for (const auto& b : bt)
        {
            const bool hv = hoverIdx == b.id && ! initVolInfo;
            s.frame (b.x, 173, b.w, 14, Cyan);
            if (hv) s.fill (b.x + 6, 176, b.w - 12, 8, Cyan);
            const Col fc = hv ? Blue : Cyan;
            if (b.id == 100) { static const int ox[7] = { 0, 13, 25, 34, 48, 64, 80 }; const std::string l = any ? "\001AllOff" : "\001AllOn"; for (size_t k = 0; k < l.size(); ++k) s.textPx (128 + ox[k], 176, std::string (1, l[k]), fc, 16); }
            else if (b.id == 101) { const std::string l = initCmd == 1 ? "Copy" : initCmd == 2 ? "Delete" : "Initial"; s.textPx (b.x + (b.w - (int) l.size() * kCellW) / 2, 176, l, fc, kCellW); }     // manual: F3 Copy / Delete / Initial
            else s.text (22, 25, "VolInfo", fc);
        }
    }
    if (initAsk)                                                        // Delete: confirmation (manual Adv. 5-3 "Are you sure?", F1 Yes / F3 No); box like the Confirmation dialogs (GUESS)
    {
        const int T = 7, b0 = 7, b1 = 31, x = b0 * kCellW - 8, w = (b1 - b0 + 1) * kCellW + 16, y = T * kCellH - 4, h = 148 - y;
        blankCells (s, x, y, w, h);
        s.fill (x + 8, y + 4, w, h, Black);
        s.fill (x, y, w, h, Black); s.fill (x + 2, y + 1, w - 4, h - 2, White); s.fill (x + 6, y + 3, w - 12, h - 6, Black);
        s.dither (x + 8, y + 4, w - 16, h - 8, Black, Blue);
        s.fill (x + 8, T * kCellH, w - 16, kCellH, White); s.text (T, b0 + 1, "Confirmation", Black);
        s.text (10, 13, "Are you sure ?", Yellow);
        const int bx[2] = { 202, 314 }, bw[2] = { 92, 76 };                                     // Yes / No as the Mark confirmation (photos 15.12. 13:08 / 13:21, Rule 4)
        for (int k = 0; k < 2; ++k)
        {
            const bool hot = mx >= bx[k] && mx < bx[k] + bw[k] && my >= 125 && my < 139;
            s.frame (bx[k], 125, bw[k], 14, Cyan);
            if (hot) s.fill (bx[k] + 6, 128, bw[k] - 12, 8, Cyan);
            const std::string lb = k == 0 ? "Yes" : "No";
            s.textPx (bx[k] + (bw[k] - (int) lb.size() * kCellW) / 2, 128, lb, hot ? Magenta : Cyan, kCellW);
            if (hot) ditherText (s, bx[k], 125, bw[k], 14);
        }
    }
    if (initVolInfo)                                                    // F2 VolInfo of the list: Volume Information on top (as the VolInfo key)
    {
        const int x = 40, y = 68, w = 560, h = 68;
        blankCells (s, x, y, w, h);
        s.fill (x + 8, y + 4, w, h, Black);
        s.fill (x, y, w, h, Black); s.fill (x + 2, y + 1, w - 4, h - 2, White); s.fill (x + 6, y + 3, w - 12, h - 6, Black); s.fill (x + 8, y + 4, w - 16, h - 8, Blue);
        s.fill (x + 8, 9 * kCellH, w - 16, kCellH, Cyan); s.text (9, 4, "Volume Information", Black);
        const auto& v = mem();
        s.text (11, 4, "Files", Yellow); s.text (11, 22, "Wave Memory", Yellow);
        static const char* lab[4] = { "Performance", "Patch", "Partial", "Sample" };
        int val[4] = { 0, 0, 0, 0 };
        for (const auto& n : v.perfNames) val[0] += ! blankName (n); for (const auto& n : v.patchNames) val[1] += ! blankName (n);
        for (const auto& p : v.partials) val[2] += ! blankName (p.name); for (size_t k = 0; k < v.samples.size(); ++k) val[3] += slotFilled ((int) k) && ! blankName (v.samples[k].name);
        for (int k = 0; k < 4; ++k) { s.text (12 + k, 4, lab[k], Cyan); s.field (12 + k, 14, 5, std::to_string (val[k]), Cyan, -1, Align::Right); }
        char b[32]; std::snprintf (b, sizeof b, "%.1f", memLoaded ? ldIntSec : std::max (0.0, 363.8 - v.usedSec)); for (char* q = b; *q; ++q) if (*q == '.') *q = ',';
        s.text (12, 22, "Total:", Cyan); s.field (12, 28, 8, "32Mbyte", Cyan, -1, Align::Right); s.field (13, 28, 8, "363,8sec", Cyan, -1, Align::Right);
        s.text (15, 22, "Free :", Cyan); s.field (15, 28, 8, std::string (b) + "sec", Cyan, -1, Align::Right);
    }
}
} // namespace s760

namespace s760 {
// ---- Perform Play 2-6 (OS records 0xa7b1e..0xaa028, manual Advanced p.3-2/3-3, Supplemental p.12) ----
int Ui::ppBarAt (int x, int y) const
{
    if (pageId != "PerfPlay1" || overlay != Overlay::None || selSample || ascii || y < 41 || y > 46 || x < 448 || x >= 640) return -1;
    return (x - 448) / 32;
}

int Ui::ppField (int x) const
{
    const int c = x / kCellW;
    if (ppPage == 4) return c >= 25 && c < 30 ? 0 : c >= 31 && c < 35 ? 1 : c >= 36 && c < 39 ? 2 : -1;
    if (ppPage == 5) return c >= 25 && c < 31 ? 0 : c >= 33 && c < 40 ? 1 : -1;
    if (ppPage >= 2 && ppPage <= 6) return c >= 25 && c < 28 ? 0 : c >= 29 && c < 32 ? 1 : c >= 33 && c < 36 ? 2 : c >= 37 && c < 40 ? 3 : -1;
    return -1;
}

std::string Ui::ppValue (int p, int f) const
{
    if (p < 0 || p >= 16) return {};
    if (ppPage == 6)
    {
        if (playName (p).empty()) return {};
        return f == 0 ? noteName (ppLP[p]) : f == 1 ? noteName (ppUP[p]) : f == 2 ? std::to_string (ppLW[p]) : std::to_string (ppUW[p]);
    }
    const int pt = part[p].patch;
    if (playName (p).empty() || pt < 0 || pt >= (int) mem().patchInfo.size()) return {};
    const auto& q = mem().patchInfo[(size_t) pt];
    static const char* outN[13] = { "A", "B", "C", "D", "1", "2", "3", "4", "5", "6", "7", "8", "-P-" };
    auto pan = [] (int v) { return v < 0 ? "L" + std::to_string (-v) : v > 0 ? "R" + std::to_string (v) : std::string ("0"); };
    switch (ppPage)
    {
        case 2: return f == 0 ? std::to_string (q.level) : f == 1 ? pan (q.pan) : f == 2 ? std::string (outN[std::max (0, std::min (12, q.outA))]) : std::string (q.prio ? "On" : "Off");
        case 3: return f == 0 ? std::to_string (q.octave) : f == 1 ? std::to_string (q.coarse) : f == 2 ? std::to_string (q.fine) : std::to_string (q.analog);
        case 4: return f == 0 ? std::to_string (q.cutoff) : f == 1 ? std::to_string (q.reso) : std::to_string (q.vsens);
        case 5: return f == 0 ? std::to_string (q.attack) : std::to_string (q.release);
        default: return {};
    }
}

bool Ui::ppEdit (int p, int f, int dir)
{
    if (p < 0 || p >= 16 || playName (p).empty()) return false;
    if (ppPage == 6)
    {
        int& v = f == 0 ? ppLP[p] : f == 1 ? ppUP[p] : f == 2 ? ppLW[p] : ppUW[p];
        const int lo = f < 2 ? 21 : 0, hi = f < 2 ? 108 : 86;                      // manual: A0-C8, fade width 0-86
        v = std::max (lo, std::min (hi, v + dir));
        if (ppLP[p] > ppUP[p]) { if (f == 0) ppUP[p] = ppLP[p]; else ppLP[p] = ppUP[p]; }
        return true;
    }
    const int pt = part[p].patch;
    if (pt < 0 || pt >= (int) mem().patchInfo.size()) return false;
    static const int ids[6][4] = { { -1, -1, -1, -1 }, { -1, -1, -1, -1 }, { 0, 1, 2, 3 }, { 4, 5, 6, 7 }, { 9, 10, 13, -1 }, { 11, 12, -1, -1 } };
    const int id = ids[std::max (0, std::min (5, ppPage))][std::max (0, std::min (3, f))];
    if (id < 0) return false;
    // the Patch Common values of the patch of the part (manual: "pages 3 through 6 are Patch parameters"): edited through the Patch Common code
    const std::string keepPage = pageId; const int keepPatch = curPatch;
    pageId = "PatchCommon"; curPatch = pt;
    const bool ch = editEnv (id, dir);
    pageId = keepPage; curPatch = keepPatch;
    return ch;
}
} // namespace s760

namespace s760 {
// ---- Com Copy / Delete (manual Advanced p.5-2..5-3) ----
// Copy: the marked sounds (none marked: the cursor row) go to vacant numbers; repeated copies get "AA", "AB", ... as the last two characters (manual);
// lower-level data is not copied, a sample is copied with its wave data. Limits 64 / 128 / 255 / 512 (manual). Volume: nothing (GUESS).
void Ui::copyExec()
{
    if ((! memLoaded && ! floppy.ok) || floppy.volumes.empty() || initTg == 0) return;
    if (! memLoaded) { memVol = floppy.volumes[0]; memLoaded = true; }
    std::vector<int> rows; for (int k = 0; k < initCount(); ++k) if (initMarks[(size_t) k]) rows.push_back (k);
    if (rows.empty() && initRow (initCur).named) rows.push_back (initCur);
    DiskVolume& v = mem();
    const int lv = initTg == 1 || initTg == 7 ? 0 : initTg == 2 || initTg == 6 ? 1 : initTg == 3 || initTg == 5 ? 2 : 3;
    auto names = [&] (int i) -> std::string { return lv == 0 ? v.perfNames[(size_t) i] : lv == 1 ? v.patchNames[(size_t) i] : lv == 2 ? v.partials[(size_t) i].name : v.samples[(size_t) i].name; };
    auto count = [&] { return lv == 0 ? (int) v.perfNames.size() : lv == 1 ? (int) v.patchNames.size() : lv == 2 ? (int) v.partials.size() : (int) v.samples.size(); };
    bool full = false;
    for (int i : rows)
    {
        if (i >= count()) continue;
        std::string nm = names (i); nm.resize (16, ' ');
        for (int a = 0; a < 26 * 26; ++a)                                       // AA, AB, ... the first one not used yet
        {
            std::string t = nm; t[14] = (char) ('A' + a / 26); t[15] = (char) ('A' + a % 26);
            bool used = false; for (int k = 0; k < count() && ! used; ++k) used = names (k).substr (0, 16) == t;
            if (! used) { nm = t; break; }
        }
        int dst = -1; for (int k = 0; k < count() && dst < 0; ++k) if (blankName (names (k))) dst = k;     // a vacant number
        if (dst < 0) { if (count() >= initCount()) { full = true; break; } dst = count(); }
        switch (lv)
        {
            case 0: if (dst >= (int) v.perfNames.size()) { v.perfNames.resize ((size_t) dst + 1); v.perfMaps.resize ((size_t) dst + 1, v.perfMaps.empty() ? DiskVolume::PerfMap() : v.perfMaps[0]); }
                    v.perfNames[(size_t) dst] = nm; if (i < (int) v.perfMaps.size()) v.perfMaps[(size_t) dst] = v.perfMaps[(size_t) i]; break;
            case 1: { const size_t n = (size_t) dst + 1; if (v.patchNames.size() < n) v.patchNames.resize (n); if (v.patchInfo.size() < n) v.patchInfo.resize (n); if (v.patchPc.size() < n) v.patchPc.resize (n, 0);
                      if (v.patchKey.size() < n) { std::array<int16_t, 88> e; e.fill (-1); v.patchKey.resize (n, e); }
                      v.patchNames[(size_t) dst] = nm; if (i < (int) v.patchInfo.size()) v.patchInfo[(size_t) dst] = v.patchInfo[(size_t) i];
                      if (i < (int) v.patchKey.size()) v.patchKey[(size_t) dst] = v.patchKey[(size_t) i]; if (i < (int) v.patchPc.size()) v.patchPc[(size_t) dst] = v.patchPc[(size_t) i]; break; }   // manual: same program number as the original
            case 2: if (dst >= (int) v.partials.size()) v.partials.resize ((size_t) dst + 1); v.partials[(size_t) dst] = v.partials[(size_t) i]; v.partials[(size_t) dst].name = nm; break;
            default: if (dst >= (int) v.samples.size()) v.samples.resize ((size_t) dst + 1); v.samples[(size_t) dst] = v.samples[(size_t) i]; v.samples[(size_t) dst].name = nm; break;
        }
    }
    v.nPerf = (int) v.perfNames.size(); v.nPatch = (int) v.patchNames.size(); v.nPartial = (int) v.partials.size(); v.nSample = (int) v.samples.size();
    initMarks.reset(); initRecalc();
    if (full) { overlay = Overlay::None; dlgHead = "Can't Execute."; dlgHeadCol = 13; tsMsg = "   Memory Full"; svSt = SvSt::CantExec; }     // manual: not possible over the limit (message text GUESS)
    if (onSound) onSound (std::make_shared<const DiskVolume> (v));
}

// Delete: the marked sounds and their lower-level data that no other sound uses (manual: dependency always checked); Volume = all of the internal memory.
// The list closes up (manual: the program number of a deleted Performance / Patch becomes the list number); references to deleted sounds become Off.
void Ui::deleteExec()
{
    if ((! memLoaded && ! floppy.ok) || floppy.volumes.empty()) return;
    if (! memLoaded) { memVol = floppy.volumes[0]; memLoaded = true; }
    if (initTg == 0) { initExec(); return; }                                    // Volume: everything (same as Initialize Volume)
    std::vector<int> rows; for (int k = 0; k < initCount(); ++k) if (initMarks[(size_t) k]) rows.push_back (k);
    if (rows.empty() && initRow (initCur).named) rows.push_back (initCur);
    if (rows.empty()) return;
    DiskVolume& v = mem();
    const int lv = initTg == 1 || initTg == 7 ? 0 : initTg == 2 || initTg == 6 ? 1 : initTg == 3 || initTg == 5 ? 2 : 3;
    std::vector<char> dPf (v.perfNames.size(), 0), dPa (v.patchNames.size(), 0), dPr (v.partials.size(), 0), dSm (v.samples.size(), 0);
    std::vector<char>& first = lv == 0 ? dPf : lv == 1 ? dPa : lv == 2 ? dPr : dSm;
    for (int i : rows) if (i < (int) first.size()) first[(size_t) i] = 1;
    const size_t nPa = std::min (v.patchNames.size(), v.patchKey.size());
    if (lv <= 0)                                                                 // patches used only by deleted performances
        for (size_t q = 0; q < nPa; ++q)
        {
            bool usedDel = false, usedKeep = false;
            for (size_t f = 0; f < v.perfMaps.size() && f < dPf.size(); ++f) for (int p = 0; p < 16; ++p) if (v.perfMaps[f].patch[p] == (int) q) (dPf[f] ? usedDel : usedKeep) = true;
            if (usedDel && ! usedKeep) dPa[q] = 1;
        }
    if (lv <= 1)                                                                 // partials used only by deleted patches
        for (size_t r = 0; r < v.partials.size(); ++r)
        {
            bool usedDel = false, usedKeep = false;
            for (size_t q = 0; q < nPa; ++q) for (int k : v.patchKey[q]) if (k == (int) r) (dPa[q] ? usedDel : usedKeep) = true;
            if (usedDel && ! usedKeep) dPr[r] = 1;
        }
    if (lv <= 2)                                                                 // samples used only by deleted partials
        for (size_t m = 0; m < v.samples.size(); ++m)
        {
            bool usedDel = false, usedKeep = false;
            for (size_t r = 0; r < v.partials.size(); ++r) for (int k = 0; k < 4; ++k) if (v.partials[r].smp[k] == (int) m) (dPr[r] ? usedDel : usedKeep) = true;
            if (usedDel && ! usedKeep) dSm[m] = 1;
        }
    auto remap = [] (const std::vector<char>& del) { std::vector<int> m (del.size(), -1); int n = 0; for (size_t i = 0; i < del.size(); ++i) if (! del[i]) m[i] = n++; return m; };
    const auto mPf = remap (dPf), mPa = remap (dPa), mPr = remap (dPr), mSm = remap (dSm);
    auto map = [] (const std::vector<int>& m, int i) { return i >= 0 && i < (int) m.size() ? m[(size_t) i] : -1; };
    for (auto& pm : v.perfMaps) for (int p = 0; p < 16; ++p) pm.patch[p] = map (mPa, pm.patch[p]);
    for (int p = 0; p < 16; ++p) v.partPatch[p] = map (mPa, v.partPatch[p]);
    for (auto& pk : v.patchKey) for (auto& k : pk) k = (int16_t) map (mPr, k);
    for (auto& pr : v.partials) for (int k = 0; k < 4; ++k) pr.smp[k] = map (mSm, pr.smp[k]);
    auto erase = [] (auto& vec, const std::vector<char>& del) { size_t w = 0; for (size_t i = 0; i < vec.size(); ++i) if (i >= del.size() || ! del[i]) { if (w != i) vec[w] = std::move (vec[i]); ++w; } vec.resize (w); };
    erase (v.perfNames, dPf); erase (v.perfMaps, dPf);
    erase (v.patchNames, dPa); erase (v.patchInfo, dPa); erase (v.patchKey, dPa); erase (v.patchPc, dPa);
    erase (v.partials, dPr); erase (v.samples, dSm);
    for (size_t q = 0; q < v.patchPc.size(); ++q) if (lv <= 1) v.patchPc[q] = (int) q;        // manual: the program number becomes the list number (GUESS: for all patches after the close-up)
    v.nPerf = (int) v.perfNames.size(); v.nPatch = (int) v.patchNames.size(); v.nPartial = (int) v.partials.size(); v.nSample = (int) v.samples.size();
    for (int p = 0; p < 16; ++p) part[p].patch = map (mPa, part[p].patch);
    curPerf = std::max (0, std::min (std::max (0, (int) v.perfNames.size() - 1), map (mPf, curPerf) < 0 ? 0 : map (mPf, curPerf)));
    curPatch = std::max (0, std::min (std::max (0, (int) v.patchNames.size() - 1), curPatch));
    curPartial = std::max (0, std::min (std::max (0, (int) v.partials.size() - 1), curPartial));
    initMarks.reset(); initRecalc(); initCur = std::min (initCur, initCount() - 1);
    if (onSound) onSound (std::make_shared<const DiskVolume> (v));
    sendAllParts(); publishParts();
}
} // namespace s760

namespace s760 {
// ---- Disk: Save System, Optimize, Convert LD[S] (OS records; manual Advanced p.3-85..3-89). Drive line like Disk Load (row 5).
// Colours: OS list records only give the text; drive line as Disk Load (photo), [Options] yellow / options white (CRT record 0x8dfea), rest GUESS.
void Ui::drawDiskSys (Screen& s) const
{
    const bool cdHover = onDiskCd (mx, my) && overlay == Overlay::None;
    const auto dl = driveList();
    const bool has = diskCd >= 0 && diskCd < (int) dl.size();
    auto cdLine = [&] { s.text (5, 20, "CD[", Yellow); if (cdHover) s.cellFill (5, 23, 16, 1, White); s.text (5, 23, has ? dl[(size_t) diskCd].label : "-1:No Drive     ", cdHover ? Blue : White); s.text (5, 39, "]", Yellow); };
    cdLine();
    const int r = overlay == Overlay::None ? my / kCellH : -1;
    if (pageId == "DiskSaveSys")
    {
        s.text (7, 2, "S-760 System", White); s.text (7, 16, "Ver. 2.24", White);          // OS record 0x97710
        s.text (9, 5, "Copyright  Roland", White);
        drawKeys (s, { "---", "---", "SaveSys", "---", "---" });
    }
    else if (pageId == "DiskOptimize")
    {
        s.text (7, 2, "[Options]", Yellow);                                                // OS record 0x8dfea (CRT): rows 4/6/8 + 3
        static const char* const op[2] = { "1.Sort in Alphabetical Order.", "2.Correction for Time Indication." };
        for (int k = 0; k < 2; ++k)
        {
            const int row = 9 + 2 * k; const bool h = r == row && mx >= 16 && mx < 38 * kCellW;
            if (h) s.cellFill (row, 1, 37, 1, White);                                     // GUESS: mouse over an option (white bar, blue text)
            if ((optMarks >> k) & 1) s.text (row, 1, "\x90", h ? Blue : White);           // check mark (GUESS: in front of the option, as in the lists)
            s.text (row, 3, op[k], h ? Blue : White);
        }
        drawKeys (s, { optMarks == 3 ? "\001AllOff" : "\001AllOn", "---", "Optimiz", "---", "---" });   // manual: F1 All On/Off, F3 Optimiz
    }
    else if (akaiOn()) drawAkai (s);
    else
    {
        s.text (5, 1, std::string ("TG[") + (cvTg ? "Tone" : "Pach") + "]", Yellow); s.text (5, 11, "Ar[***]", Yellow);    // OS record 0x96364, manual p.3-88 (TG Pach / Tone, Ar = area)
        s.cellFill (7, 0, 30, 1, Yellow); s.text (7, 1, "0files", Blue); s.text (7, 23, "Time", Blue);                     // GUESS: list head as Disk Load; no S-550/W-30 CD-ROM in the emulator -> empty list
        drawKeys (s, { "\001AllOn", "---", "ConvLD", "---", "---" });
    }
}

bool Ui::diskSysClick (int x, int y, int dir)
{
    if (onDiskCd (x, y)) { overlay = Overlay::SelectDrive; menuTab = -1; hoverIdx = itemAt (x, y); menuCur = -1; return true; }
    const int k = keyAt (x, y), r = y / kCellH;
    const bool cd = diskCd >= 0 && diskCd < (int) driveList().size() && driveList()[(size_t) diskCd].label.find ("CD") != std::string::npos;
    if (pageId == "DiskSaveSys")
    {
        if (k == 2) { dlgHead = "Can't Execute."; dlgHeadCol = 13; tsMsg = diskCd < 0 ? "Can't Communicate" : "  Not supported"; svSt = SvSt::CantExec; return true; }   // manual: no drive -> "Can't Communicate"; saving the system is not emulated (GUESS text)
        return false;
    }
    if (pageId == "DiskOptimize")
    {
        if (dir <= 0 && (r == 9 || r == 11) && x >= 16 && x < 38 * kCellW) { optMarks ^= 1 << ((r - 9) / 2); return true; }
        if (k == 0) { optMarks = optMarks == 3 ? 0 : 3; return true; }
        if (k == 2) { dlgHead = "Can't Execute."; dlgHeadCol = 13; tsMsg = diskCd < 0 ? "Can't Communicate" : cd ? "   CD-ROM Drive" : "  Not supported"; svSt = SvSt::CantExec; return true; }   // manual p.3-86: CD-ROM cannot be optimized; optimizing an image is not emulated (GUESS)
        return false;
    }
    if (akaiOn()) return akaiClick (x, y, dir);
    if (dir <= 0 && r == 5 && x >= 16 && x < 144) { cvTg ^= 1; return true; }          // TG Pach / Tone (GUESS: click toggles)
    if (k == 2) { dlgHead = "Can't Execute."; dlgHeadCol = 13; tsMsg = diskCd < 0 ? "Can't Communicate" : "     No Data"; svSt = SvSt::CantExec; return true; }   // GUESS text
    return false;
}
} // namespace s760

namespace s760 {
// ---- List/Name switch (file symbol) of the pages beside Perform Play / the sample pages (manual OP-760-1 p.3-4 / 4-4; user 13.12.: the same on every page)
int Ui::symKind (int x, int y, int& arg, int& sx, int& sy) const
{
    arg = 0; sx = sy = 0;
    if (x < 0 || y < 0 || overlay != Overlay::None || ascii || selSample || selPatch || svDialog() || sampSt != SampSt::Idle || bootStage > 0) return 0;
    if (! memLoaded && (! floppy.ok || floppy.volumes.empty())) return 0;
    const int r = y / kCellH, c = x / kCellW;
    sx = c * kCellW; sy = r * kCellH;
    const auto& v = mem();
    if (c == 0 && r == 4)
    {
        if ((pageId == "PerfEQ" || pageId == "ChannelConv" || pageId == "CopyMidiEQ" || pageId == "MidiFilter" || pageId == "PerfUtility" || pageId == "ListenDelete") && playCount() > 0) return 1;
        if ((pageId == "PatchCommon" || pageId == "PatchSplit" || pageId == "PatchControl" || pageId == "PatchQS") && patchCount() > 0) { arg = -3; return 2; }
        if (pageId == "PerfQS" && patchCount() > 0) { arg = qsPart >= 0 && qsPart < 16 ? qsPart : -3; return 2; }
        if ((isPartPage() || pageId == "PartialQS") && ! v.partials.empty()) return 3;
    }
    if (c == 0 && r == 7 && pageId == "PatchSplit" && ! v.partials.empty()) { arg = 1; return 3; }
    if (c == 0 && r >= 8 && r <= 11 && pageId == "PartialSMT" && ! v.samples.empty()) { arg = r - 8; return 4; }
    if (c == 0 && (r == 6 || r == 10) && (pageId == "Insert" || pageId == "Mixing" || pageId == "Combine") && loopSample() >= 0) { arg = r == 6 ? 10 : 11; return 4; }
    if (c == 15 && r == 16 && pageId == "SysMIDI" && ! v.samples.empty()) { arg = 20; return 4; }
    return 0;
}

bool Ui::symClick (int x, int y, int dir)
{
    int arg, sx, sy; const int k = symKind (x, y, arg, sx, sy);
    if (! k) return false;
    auto name = [&] (int code, const std::string& nm) { patNameIdx = code; std::string n = nm; while (! n.empty() && n.back() == ' ') n.pop_back(); asciiBuf = n; asciiOw = true; asciiCur = std::min (15, (int) n.size()); ascii = true; };
    auto& v = mem();
    if (dir > 0)                                                                         // right button: Name (ASCII keyboard)
    {
        if (k == 1) { const int pi = std::max (0, std::min ((int) v.perfNames.size() - 1, curPerf)); name (10000 + pi, v.perfNames[(size_t) pi]); }
        else if (k == 2) { const int pi = arg >= 0 ? part[arg].patch : std::max (0, std::min (patchCount() - 1, curPatch)); if (pi >= 0 && pi < patchCount()) name (pi, v.patchNames[(size_t) pi]); }
        else if (k == 3) { if (arg == 1) splitSync(); const int pi = arg == 1 ? splPart - 1 : std::max (0, std::min ((int) v.partials.size() - 1, curPartial)); if (pi >= 0 && pi < (int) v.partials.size()) name (20000 + pi, v.partials[(size_t) pi].name); }
        else
        {
            int q = -1;
            if (arg < 4) { if (curPartial >= 0 && curPartial < (int) v.partials.size()) q = v.partials[(size_t) curPartial].smp[arg]; }
            else q = arg == 10 ? inSlot1() : arg == 11 ? inSlot2() : sys.srcSmp;
            if (q >= 0 && q < (int) v.samples.size()) name (30000 + q, v.samples[(size_t) q].name);
        }
        return true;
    }
    if (k == 1) { patPart = -2; selPatch = true; patTop = 0; patCur = -1; patSort = 0; }
    else if (k == 2) { patPart = arg; selPatch = true; patTop = 0; patCur = -1; patSort = 0; }
    else if (k == 3) { patPart = -4; ptFor = arg; selPatch = true; patTop = 0; patCur = -1; patSort = 0; }
    else { smpFor = arg; selSample = true; selTop = 0; selCur = -1; }
    return true;
}
} // namespace s760


namespace s760 {
// Wave area of Time Stretch (overview, play bar, strip with the zoom box, detail with its bar, left play boxes, move boxes, violet frames, right panel);
// Rule 5 (user 12.12.): every Sample page with these boxes works like the Loop page -> also Truncate, Cut & Splice, Area Erase, Bit Convert (From / To = their own values)
void Ui::drawTsWave (Screen& s, const DiskVolume::Smp* sm, double kStrip) const
{
    kStrip = (double) (wg().in1 - wg().in0) / 65535.0;                                                    // wave rule (firmware 0x3D1B8): rows = value * height of the strip / 65535 (user 14.12.: the Time Stretch strip was too coarse)
    if (sm && pageId != "TimeStretch")                                                                   // hover on the From / To label (as Time Stretch: bar in the label colour, text blue; Rule 4)
    {
        const int hp = tsPointAt (mx, my), tr = pageId == "Truncate" || pageId == "AreaErase" ? 9 : 8;
        if (hp == 0) { s.cellFill (7, 4, 4, 1, Yellow); s.text (7, 4, "From", Blue); } else if (hp == 1) { s.cellFill (tr, 4, 2, 1, Yellow); s.text (tr, 4, "To", Blue); }
    }
        const WaveGeo g = wg();
        // graphs (photo f27fb15c, every line 1 px): overview 113-119, strip 121-152 with the thick line 124-125, zoom box 125-152, detail as on the Loop page
        if (g.kind != 0) { sampleGraphs (s, g.kind == 1 ? 0 : 1, 0); s.fill (32, 114, 2, g.kind == 1 ? 10 : 6, Black); }      // boxes of the photo of the page (Rule 1); no start marker (only the From..To bar)
        else {
        s.fill (30, 113, 465, 7, Black); s.fill (30, 121, 465, 32, Black);                                              // row 120 between overview and strip stays blue (capture 15:54; user 11.12.: no black line between the boxes)
        for (int y : { 113, 119, 121, 152 }) s.fill (30, y, 465, 1, Yellow);
        s.fill (30, 124, 465, 2, Yellow);
        s.fill (30, 113, 2, 7, Yellow); s.fill (493, 113, 2, 7, Yellow); s.fill (30, 121, 2, 32, Yellow); s.fill (493, 121, 2, 32, Yellow);
        s.fill (11, 125, 14, 1, Yellow); s.fill (10, 125, 2, 28, Yellow); s.fill (23, 125, 2, 28, Yellow); s.fill (10, 152, 15, 1, Yellow); s.fill (12, 126, 11, 26, Black); }
        if (sm && ! sm->pcm.empty())
        {
            const long words = std::max (1L, sm->blocks * 4608L), n = (long) sm->pcm.size();
            const double spc = (double) words / g.cols;                                                                          // words per screen pixel (photos: 13824 -> 59, 9216 -> 39)
            auto px = [&] (long pos) { return std::min (491, 32 + 2 * (int) ((double) pos / spc)); };
            const int a0 = px (wF());
            { const int l = std::max (32, a0), r = std::min (494, std::max (a0 + 2, px (wT() >= 0 ? wT() : sm->susE))); if (r > l) s.fill (l, g.kind == 1 ? 114 : 115, r - l, 3, Cyan); }      // Bit Convert: rows 115-117 (capture 14.12. BC Param)      // From .. To, stays inside the yellow box (x 32-493, user 12.12.)                                    // From .. To (photo 13438c6e: 1753 .. 5554 = x 90 .. 220), 208 screen pixels like the Loop page
            s.fill (32, g.cen, 461, 1, White);                                                                                  // centre line
            const bool hl = ! tsDrag && tsZoomOn && tsCur >= 0 && tsCur < n;                                                                            // cursor: highlighted window of the detail (photo 0dbfcb7a)
            long dw0 = 0, dws = 1; tsDetWin (dw0, dws);                                                                     // the cyan window = what the detail shows (Zoom X)
            const int hx0 = 32 + 2 * (int) ((double) (tsHas ? tsAa : std::max (0L, dw0)) / spc), hw = tsHas ? std::max (2, px (tsAb) - hx0) : std::max (2, 2 * ((int) std::ceil (213.0 * (double) dws / spc)));
            auto boxFill = [&] (int x0, int w) { const int l = std::max (32, x0), r = std::min (494, x0 + w); if (r > l) s.fill (l, g.in0, r - l, g.in1 - g.in0, Cyan); };      // stays inside the yellow frame of the wave box (rows 126-151, x 32-493), like the Loop page (user 12.12.)
            if (hl) boxFill (hx0, hw);
            if (tsDrag && tsDb > tsDa) { const int d0 = px (tsDa); boxFill (d0, std::max (2, px (tsDb) - d0)); }                  // while dragging (as on the Loop page): cyan field + red wave, the old window and the detail stay/vanish as there
            for (int x = 0; x < (g.kind == 0 ? 416 : 462); x += 2)
            {
                const long a = std::min (n - 1, (long) ((double) (x / 2) * spc) + 4), b = std::min (n, std::max (a + 1, (long) ((double) (x / 2 + 1) * spc) + 4));
                if (a >= n - 1 && (long) ((double) (x / 2) * spc) + 4 >= n) break;
                int lo = 0, hi = 0; for (long i = a; i < b; ++i) { lo = std::min<int> (lo, sm->pcm[(size_t) i]); hi = std::max<int> (hi, sm->pcm[(size_t) i]); }
                const int up = std::min (g.up, (int) std::floor (hi * kStrip)), dn = std::min (g.dn, (int) std::floor (-lo * kStrip));      // clipped to the inside of the yellow box (wave rule + "nothing runs over a yellow box")
                const bool inHl = hl && 32 + x >= hx0 && 32 + x < hx0 + hw; const bool inDr = tsDrag && 32 + x + 1 >= px (tsDa) && 32 + x <= px (std::max (tsDa, tsDb));
                s.fill (32 + x, g.cen - up, 2, up + dn + 1, inDr ? Red : inHl ? Blue : White);
            }
            if (tsTime >= 0) s.fill (px (tsTime), g.in0, 2, g.in1 - g.in0, Red);                                                                 // red line (Current Point) in the strip
            if (g.kind == 0 && sm->susE < words && (long) sm->pcm.size() < sm->susE) s.fill (px (sm->susE), 121, 2, 17, White);                // End marker when the data stops before "End" (photo 0dbfcb7a)
            if (plZone == 14 && plMode != 0 || (plZone == 14 && plPos > 0))                                                      // play display (captures 15:35): red bar in the play bar from From to the position, red line in the strip
            {
                const int xa = px (plA), xb = px ((long) plPos);
                s.fill (std::min (xa, xb), g.pb0 + 1, std::max (2, std::abs (xb - xa) + 2), 2, plMode == 2 ? Green : Red);       // red = from Start / From, green = marked area (Loop page)
                s.fill (xb, g.in0, 2, g.in1 - g.in0, Red);
            }
        }
        // detail: boxes on the left, frame, bars, bracket
        if (g.kind == 0) {
        s.fill (11, 158, 14, 1, Yellow); s.fill (10, 158, 2, 33, Yellow); s.fill (23, 159, 2, 32, Yellow); s.fill (10, 190, 15, 1, Yellow); s.fill (12, 159, 11, 31, Black);
        s.fill (30, 158, 465, 1, Yellow); s.fill (30, 190, 465, 1, Yellow); s.fill (30, 159, 2, 31, Yellow); s.fill (493, 159, 2, 31, Yellow); s.fill (32, 159, 461, 31, Black);
        s.fill (46, 155, 429, 2, Black); s.fill (46, 154, 429, 1, Yellow); s.fill (46, 157, 429, 1, Yellow); s.fill (46, 154, 2, 4, Yellow); s.fill (473, 154, 2, 4, Yellow);       // row 153 stays blue (like Loop & Smoothing)
        s.fill (44, 159, 3, 31, Yellow); s.fill (478, 159, 3, 31, Yellow); s.fill (474, 159, 1, 31, Yellow); }
        { long w0 = 0, wst = 1; if (sm && tsDetWin (w0, wst))                                                                    // detail of the cursor or of the marked area (photo 0dbfcb7a, user 11.12.)
          { tsDetailPlot (s, sm->pcm, w0, 48, 474, 174, 14, tsZoomY, sm->susE, (int) wst, opNorm, tsLvPos());
            if (plZone == 14)                                                                                              // green play bar + red line while the position is inside the window (captures 15:35)
            { const long wl = (long) 213 * wst; if ((long) plPos >= w0 && (long) plPos < w0 + wl) { const int xp = 48 + 2 * (int) (((long) plPos - w0) / wst); s.fill (48, g.kind == 0 ? 155 : 156, std::max (2, xp - 48), g.kind == 0 ? 2 : 1, Green); s.fill (xp, 159, 2, 31, Red); } }
            { const long sp = wS() == 0 ? wF() : (wT() >= 0 ? wT() : sm->susE); if (sp >= w0 && sp < w0 + 213 * wst) s.fill (48 + 2 * (int) ((sp - w0) / wst), 159, 2, 31, Green); }      // selected point = green line (manual p.4-9, Rule 4)
            if (tsTime >= w0 && tsTime < w0 + 213 * wst) s.fill (48 + 2 * (int) ((tsTime - w0) / wst), 159, 2, 31, Red); } }          // red line (Current Point) in the detail
        if (sm && overlay == Overlay::None && ! ascii && ! selSample)                                                   // mouse over a box: its frame turns violet (rule of the Loop & Smoothing page; zones GUESSED from the drawn frames)
        {
            struct Z { int x, y, w, h; };
            const Z zt[9] = { { 30, g.ov0, 465, g.ov1 - g.ov0 }, { 30, g.pb0, 465, g.pb1 - g.pb0 }, { 30, g.st0, 465, g.st1 - g.st0 }, { 10, g.lb0, 15, g.lb1 - g.lb0 }, { 46, g.kind == 0 ? 154 : 155, 429, g.kind == 0 ? 4 : 3 }, { 46, 158, 429, 33 }, { 10, 158, 15, 33 }, { 30, 158, 15, 33 }, { 480, 158, 15, 33 } };       // one violet frame per yellow box, like the Loop page (kQlZn): overview, play bar of the strip (yellow 121-124), wave of the strip (yellow 125-152), left box, play bar above the detail, detail, left box, scroll boxes (user 12.12.)       // detail frame = inside of the bracket (device capture 15:26: violet frame x 46-474); scroll boxes like the Loop page
            for (const auto& q : zt) if (mx >= q.x && mx < q.x + q.w && my >= q.y && my < q.y + q.h)
            { s.fill (q.x, q.y, q.w, 1, Magenta); s.fill (q.x, q.y + q.h - 1, q.w, 1, Magenta); s.fill (q.x, q.y, 2, q.h, Magenta); s.fill (q.x + q.w - 2, q.y, 2, q.h, Magenta); break; }
        }
        {   // right panel (as the panel of the other Sample pages)
            s.text (14, 32, "[", Cyan); s.text (14, 34, "---", Cyan); s.text (14, 38, "]", Cyan);
            s.text (16, 32, "[", Yellow); s.text (16, 34, "---", White); s.text (16, 38, "]", Yellow);
            static const char* ax[3] = { "X", "Y", "L" };
            for (int i = 0; i < 3; ++i) { const int row = 18 + i; s.text (row, 32, "[", Yellow); s.text (row, 33, ax[i], Yellow); s.text (row, 34, ":", Yellow); s.text (row, 35, "---", White); s.text (row, 38, "]", Yellow); }
            s.frame (506, 173, 124, 14, Cyan); s.text (22, 32, "W.Graph", Cyan);
        }
        if (plZone == 14) { s.fill (32 * kCellW, 14 * kCellH, 7 * kCellW, kCellH, Blue); s.text (14, 32, "[", Cyan); s.field (14, 34, 4, std::to_string (plPct) + "%", Cyan, -1, Align::Right); s.text (14, 38, "]", Cyan); }       // capture 15:35: "[ 12%]"
        if (sm && overlay == Overlay::None && ! ascii && ! selSample)
        {
            const bool hw = mx >= 506 && mx < 630 && my >= 173 && my < 187;                                                // W.Graph: text cells cyan, text blue (as on the Loop page)
            if (hw) { s.cellFill (22, 32, 7, 1, Cyan); s.text (22, 32, "W.Graph", Blue); }
        }
        if (sm && tsZoomOn && tsCur >= 0 && ! opNorm) { const bool hl = tsLAt (mx, my); s.fill (35 * kCellW, 20 * kCellH, 3 * kCellW, kCellH, Blue); s.field (20, 35, 3, tsMoveL ? "On" : "Off", hl ? Blue : White, hl ? (int) White : -1, Align::Left); }      // Fast: L On / Off like the enlarged view (Rule 4; Norm1 keeps "---", capture 12:53)
        if (sm && tsZoomOn && tsCur >= 0) { s.fill (35 * kCellW, 18 * kCellH, 3 * kCellW, 2 * kCellH, Blue); if (tsXAt (mx, my)) { s.cellFill (18, 35, 3, 1, White); tsZoomIcons (s, 562, 145, Blue); } else tsZoomIcons (s, 562, 145); { const bool hy = tsYAt (mx, my); s.field (19, 35, 3, tsZoomY == 0 ? "Max" : std::to_string (tsZoomY), hy ? Blue : White, hy ? (int) White : -1, tsZoomY == 0 ? Align::Left : Align::Right); } }
        if (tsSt > 0)                                                                                                       // photo 98cd7098: "!!Now Working  .0" (message line; the look of Disk Save)
        {
            if (tsSt == 2) s.textPx (26, 16, "!!", Yellow, 8); else for (int xo : { 2, 10 }) { s.fill (2 * kCellW + xo, 2 * kCellH, 2, 5, Yellow); s.fill (2 * kCellW + xo, 2 * kCellH + 6, 2, 1, Yellow); }
            s.text (2, 3, tsSt == 2 ? "Complete" : "Now Working", Yellow);
            if (tsSt == 1) { s.text (2, 19, ".", Cyan); s.text (2, 20, "0", Cyan); }                                          // ".0" in cyan (meaning GUESSED: time left)
        }
        if (sm) { const bool hf = overlay == Overlay::None && ! ascii && ! selSample && my / kCellH == 16 && mx / kCellW >= 32 && mx / kCellW < 39; s.fill (33 * kCellW, 16 * kCellH, 5 * kCellW, kCellH, hf ? White : Blue); const Col fc = hf ? Blue : White; if (opNorm) s.text (16, 33, "Norml", fc); else s.text (16, 34, "Fast", fc); }      // hover: lit like Point on the Loop page (GUESS)                // value of the speed box (Loop page: Fast)
}
} // namespace s760

namespace s760 {
long& Ui::wF() const { auto* t = const_cast<Ui*> (this); if (pageId == "Insert" || pageId == "Mixing" || pageId == "Combine") return inTarget == 0 ? t->inF1 : t->inF2; return pageId == "Truncate" || pageId == "AreaErase" ? t->trFrom : pageId == "CutSplice" ? t->csFrom : pageId == "BitConvert" ? t->bcFrom : t->tsFrom; }
long& Ui::wT() const { auto* t = const_cast<Ui*> (this); if (pageId == "Insert" || pageId == "Mixing" || pageId == "Combine") return inTarget == 0 ? t->inT1 : t->inT2; return pageId == "Truncate" || pageId == "AreaErase" ? t->trTo : pageId == "CutSplice" ? t->csTo : pageId == "BitConvert" ? t->bcTo : t->tsTo; }
int& Ui::wS() const { auto* t = const_cast<Ui*> (this); if (pageId == "Insert" || pageId == "Mixing" || pageId == "Combine") return inTarget == 0 ? t->inSel1 : t->inSel2; return pageId == "Truncate" || pageId == "AreaErase" ? t->trSel : pageId == "CutSplice" ? t->csSel : pageId == "BitConvert" ? t->bcSel : t->tsSel; }
} // namespace s760

namespace s760 {
// Insert / Mixing / Combine: two groups of boxes (Source1 at y 113, Source2 at y 153): overview, play bar, strip, left box (sampleGraphs kind 2)
int Ui::inZone (int x, int y, int& g) const
{
    if (! inWaveLike() || tsSearch || loopSample() < 0) { g = -1; return -1; }
    for (g = 0; g < 2; ++g)
    {
        const int d = 40 * g;
        if (x >= 10 && x < 25 && y >= 131 + d && y < 152 + d) return 3;
        if (x < 30 || x >= 495) continue;
        if (y >= 113 + d && y < 125 + d) return 0;
        if (y >= 126 + d && y < 130 + d) return 1;
        if (y >= 130 + d && y < 152 + d) return 2;
    }
    g = -1; return -1;
}

void Ui::inPlay (int g, bool bar, int x, int y)
{
    const int slot = g == 0 ? inSlot1() : inSlot2();
    if (slot < 0 || slot >= (int) mem().samples.size()) return;
    const auto& m = mem().samples[(size_t) slot]; const long n = std::max (1L, (long) m.pcm.size());
    plSmp = slot; plGrp = g; plInBar = bar; plZone = 15; plMode = 1; plWrap = false;
    if (bar) { plA = std::max (0L, std::min (n - 1, m.startW)); plB = n - 1; }                                     // red bar: the whole sample from Start (as Time Stretch / Loop)
    else                                                                                                         // left box: From..To of the group (Combine: Source1 up to To, Source2 from From)
    {
        const long f = g == 0 ? (pageId == "Combine" ? 0 : inF1) : inF2, t = g == 0 ? inT1 : (pageId == "Combine" ? -1 : inT2);
        plA = std::max (0L, std::min (n - 1, f)); plB = std::max (plA, std::min (n - 1, t >= 0 ? t : m.susE));
    }
    plUpdate (x, y); plPos = plDir < 0 ? (double) plB : (double) plA; ++plId; plSend (true);
}
} // namespace s760

namespace s760 {
// Boxes of the wave area per page (Rule 1: the measured photos; Rule 5: the same functions everywhere). in0..in1 = inside of the strip (marking, lines),
// cen / up / dn = centre line and the largest excursion that stays inside the strip (wave rule: min/max bars, nothing over a yellow box)
Ui::WaveGeo Ui::wg() const
{
    if (pageId == "Truncate" || pageId == "AreaErase" || pageId == "CutSplice")    // sampleGraphs kind 0: overview 113-124, strip frame 126-153 with the thick line 130-131, left box 131-153
        return { 1, 113, 125, 126, 131, 131, 154, 131, 154, 132, 153, 140, 8, 12, 231.0 };      // user 14.12.: violet frame of box 1 ends on its bottom line (124), box 3 starts on the lower row of the thick line (131)
    if (pageId == "BitConvert")                                                   // sampleGraphs kind 1: overview 113-120, strip frame 122-153 with the thick line 126-127, left box 127-153
        return { 2, 113, 121, 122, 127, 127, 154, 127, 154, 128, 153, 138, 10, 14, 231.0 };      // (Rule 4: as Truncate)
    return { 0, 113, 120, 121, 125, 125, 153, 125, 153, 126, 152, 138, 12, 13, 234.5 };     // Time Stretch (photo f27fb15c)
}
} // namespace s760

namespace s760 {
Ui::WGeoW Ui::wgw() const
{
    if (pageId == "Insert" || pageId == "Mixing" || pageId == "Combine")             // captures 13.12. 11:40-11:46: overview 49-59, strip frame 62-102 with the thick line 66-67, left box 67-102
        return { 49, 60, 62, 66, 66, 103, 67, 103, 68, 102, 84, 16, 17, 66 };
    return { 49, 56, 58, 63, 63, 103, 63, 103, 64, 102, 82, 18, 19, 62 };          // Time Stretch (capture 12.12. 13:14)
}
} // namespace s760

namespace s760 {
// Zoom X of the wave pages (Rule 5: the X field of the Loop page): left button = Dec = zoom in, right = Inc = zoom out; levels 1 / 3 / 6 / 13 words per column, then Max
bool Ui::tsXAt (int x, int y) const
{
    if (! tsLike() || overlay != Overlay::None || ! tsZoomOn || tsSt != 0 || loopSample() < 0) return false;
    const int r = y / kCellH, c = x / kCellW;
    return tsSearch ? (r == 23 && c >= 16 && c <= 18) : (r == 18 && c >= 35 && c <= 37);
}
void Ui::tsXStep (int dir)
{
    const int q = loopSample(); if (q < 0) return;
    if (tsHas)                                                                                          // a marked area: the next level from its length (as the Loop page), the area is dropped
    {
        const long cur = std::max (1L, tsAb - tsAa), nc = tsSearch ? 271 : 213; int nz = tsZx;
        if (dir < 0) { nz = 0; for (int k = 3; k >= 0; --k) if (nc * kZoomStr[k] < cur) { nz = k; break; } }
        else { nz = 4; for (int k = 0; k < 4; ++k) if (nc * kZoomStr[k] > cur) { nz = k; break; } }
        tsCur = tsAa + cur / 2; tsHas = false; tsZx = nz; return;
    }
    tsZx = std::max (0, std::min (4, tsZx + (dir < 0 ? -1 : 1)));
}
} // namespace s760

namespace s760 {
int Ui::wgFieldAt (int x, int y) const
{
    if (! tsLike() || ! tsSearch || overlay != Overlay::None || ascii || selSample || tsSt != 0 || loopSample() < 0 || y / kCellH != 13) return 0;
    const int c = x / kCellW;
    if (c >= 22 && c <= 28) return 1;
    if (c >= 32 && c <= 37 && pageId != "TimeStretch") return 2;                                       // (Time Stretch shows From - To there, capture 12.12.)
    return 0;
}
void Ui::wgStep (int f, int dir, int n)
{
    const int q = loopSample(); if (q < 0) return;
    auto& sm = mem().samples[(size_t) q]; const long np = std::max (1L, (long) sm.pcm.size());
    long& pt = wS() == 0 ? wF() : wT(); if (wS() != 0 && pt < 0) pt = sm.susE;
    if (f == 1) { pt = std::max (0L, std::min (np - 1, pt + (long) dir * n)); if (wS() == 0 && wT() >= 0 && pt >= wT()) pt = wT() - 1; return; }
    if (pt < 0 || pt >= np) return;
    sm.pcm[(size_t) pt] = (int16_t) std::max (-32768, std::min (32767, (int) sm.pcm[(size_t) pt] + dir * n));       // rewrites the wave (manual)
    if (onSound) onSound (std::make_shared<const DiskVolume> (mem()));
}
} // namespace s760

namespace s760 {
// label bar of From / -Fade / To / -Fade (Truncate, Area Erase), From / To / Fade (Cut & Splice), From / To (Bit Convert): white cols 4-21, label blue (captures 14.12. 08:16 / 08:25)
void Ui::trLabelBar (Screen& s, int row) const
{
    const bool tr = pageId == "Truncate" || pageId == "AreaErase";
    s.cellFill (row, 4, 18, 1, White);
    const char* l = tr ? (row == 7 ? "From" : row == 9 ? "To" : "-Fade") : (row == 7 ? "From" : row == 8 ? "To" : "Fade");
    s.text (row, tr && (row == 8 || row == 10) ? 5 : 4, l, Blue);
}
} // namespace s760

namespace s760 {
bool Ui::opBoxAt (int x, int y) const
{
    if ((pageId != "CompExpand" && pageId != "DigitalFilter" && pageId != "RateConvert") || overlay != Overlay::None || ascii || selSample || svDialog() || loopSample() < 0) return false;
    if (x < 26 || x >= 614 || y < 126 || y > 181) return false;
    return ceHit (x, y) == 0;
}
} // namespace s760

namespace s760 {
// Recover (manual: "F5 Recover will restore the data to the condition it was in before the command was executed"; System: Recover Function On/Off).
// One level: the whole sample record (wave, length, loop points) before the last Exec of a Sample page; Recover puts it back (GUESS: one step, the backup is used up).
bool Ui::recPage() const
{
    static const char* kP[] = { "LoopSmooth", "TimeStretch", "Truncate", "AreaErase", "CutSplice", "BitConvert", "RateConvert", "CompExpand", "DigitalFilter", "Insert", "Mixing", "Combine" };
    bool on = false; for (const char* p : kP) if (pageId == p) on = true;
    if (! on || overlay != Overlay::None || svDialog() || (pageId == "LoopSmooth" && (qsLoop || lsWide))) return false;
    if (tsSearch || trSearch || csSearch || bcSearch) return false;                                   // W.Graph: F4 is "---"
    if (opSt != 0 || tsSt != 0 || dfSt != 0) return false;                                            // while working
    return true;
}
void Ui::recSave (int q)
{
    recIdx = -1;
    if (! sys.recover || q < 0 || q >= (int) mem().samples.size()) return;                              // Recover Function Off: nothing is kept (manual)
    recBak = mem().samples[(size_t) q]; recIdx = q; recFreed = tsFreed;
}
void Ui::recRestore()
{
    if (recIdx < 0 || recIdx >= (int) mem().samples.size()) return;
    mem().samples[(size_t) recIdx] = recBak; tsFreed = recFreed; recIdx = -1; recBak = DiskVolume::Smp();
    tsCur = -1; tsHas = false; tsTime = -1; tsZoomOn = false;
    if (onSound) onSound (std::make_shared<const DiskVolume> (mem()));
}
} // namespace s760

namespace s760 {
// ---- Convert LD[A]: Akai S1000 / S3000 CD-ROM (supplemental manual p.10; OS records 0x9647c / 0x96636: "[------------]" col 12, "****" col 33, keys ConvLD).
// Layout below the drive line GUESSED (no photo): row 6 Part[A] / Volm[name], row 7 list head, rows 8-22 the programs of the volume.
bool Ui::akaiOn() const
{
    if (pageId != "DiskConvert" || ! onCd) return false;
    const CdDev d = onCd();
    if (d.id < 0 || d.size == 0 || ! d.read) { if (! akaiKey.empty()) { akaiKey.clear(); akaiOk = false; akPart = akVol = akTop = 0; akCur = -1; akMarks.clear(); } return false; }   // disc ejected
    if (diskCd != d.id) return false;
    const std::string key = d.name + "/" + std::to_string (d.size);
    if (key != akaiKey) { akaiKey = key; akaiOk = akai.open (d.read, d.size); akPart = akVol = akTop = 0; akCur = -1; akMarks.clear(); }   // another disc: marks and position start fresh
    return akaiOk;
}

std::vector<int> Ui::akaiProgs() const
{
    std::vector<int> r;
    if (akPart < 0 || akPart >= (int) akai.parts.size() || akVol < 0 || akVol >= (int) akai.parts[(size_t) akPart].vols.size()) return r;
    akai.listFiles (akPart, akVol);
    const auto& fs = akai.parts[(size_t) akPart].vols[(size_t) akVol].files;
    for (size_t i = 0; i < fs.size(); ++i) if (fs[i].type == 'p') r.push_back ((int) i);
    return r;
}

int Ui::akaiFieldAt (int x, int y) const
{
    if (overlay != Overlay::None || selSample || ascii) return -1;
    const int r = y / kCellH, c = x / kCellW;
    if (r == 6) { if (c >= 1 && c < 8) return 1; if (c >= 8 && c < 26) return 2; return -1; }
    if (r >= 8 && r < 23 && c < 30) { const int i = akTop + r - 8; return i < (int) akaiProgs().size() ? 100 + i : -1; }
    return -1;
}

void Ui::akaiStep (int f, int dir)
{
    const int np = (int) akai.parts.size();
    if (f == 1 && np > 0) { akPart = std::max (0, std::min (np - 1, akPart + dir)); akVol = 0; }
    if (f == 2 && akPart < np) { const int nv = (int) akai.parts[(size_t) akPart].vols.size(); akVol = std::max (0, std::min (std::max (0, nv - 1), akVol + dir)); }
    akTop = 0; akCur = -1; akMarks.clear(); akDone = 0;                                       // manual: the marks are cancelled when the target changes (GUESS: also Part / Volm)
}

void Ui::drawAkai (Screen& s) const
{
    s.cellFill (3, 0, 19, 1, White); s.text (3, 1, "Convert LD[A]", Black);                   // title of the OS record (0x9647c)
    if (akDone) { s.cellFill (2, 0, 40, 1, Blue); s.textPx (26, 16, "!!", Yellow, 8); s.text (2, 3, "Complete", Yellow); }
    const int f = akaiFieldAt (mx, my);
    const int np = (int) akai.parts.size(), pp = std::max (0, std::min (np - 1, akPart));
    const bool hv = np > 0 && pp < np && ! akai.parts[(size_t) pp].vols.empty();
    const std::string vn = hv ? akai.parts[(size_t) pp].vols[(size_t) std::max (0, std::min ((int) akai.parts[(size_t) pp].vols.size() - 1, akVol))].name : std::string ("------------");
    if (f == 1) s.cellFill (6, 1, 7, 1, White);
    s.text (6, 1, "Part", f == 1 ? Blue : Yellow); s.text (6, 5, "[", f == 1 ? Blue : Yellow); s.text (6, 6, std::string (1, (char) ('A' + pp)), f == 1 ? Blue : White); s.text (6, 7, "]", f == 1 ? Blue : Yellow);
    if (f == 2) s.cellFill (6, 8, 18, 1, White);
    std::string v12 = vn; v12.resize (12, ' ');
    s.text (6, 8, "Volm", f == 2 ? Blue : Yellow); s.text (6, 12, "[", f == 2 ? Blue : Yellow); s.text (6, 13, v12, f == 2 ? Blue : White); s.text (6, 25, "]", f == 2 ? Blue : Yellow);
    const auto pr = akaiProgs();
    s.cellFill (7, 0, 30, 1, Yellow); s.text (7, 1, std::to_string (pr.size()) + "files", Blue);
    if (akSt >= 2)                                                                              // as Load: "Load....  volume", log rows 8-23, "!!Now Working n"
    {
        s.text (4, 1, "Load....", White); s.text (4, 9, ldVol, White);
        const int from = std::max (0, (int) ldLog.size() - 15);
        for (int i = from; i < (int) ldLog.size(); ++i) { const int r = 8 + i - from; const std::string& t = ldLog[(size_t) i]; if (! t.empty() && t[0] == '#') s.text (r, 0, t, Yellow); else s.text (r, 3, t, White); }
        s.cellFill (2, 0, 40, 1, Blue);
        for (int xo : { 2, 10 }) { s.fill (2 * kCellW + xo, 2 * kCellH, 2, 5, Yellow); s.fill (2 * kCellW + xo, 2 * kCellH + 6, 2, 1, Yellow); }
        s.text (2, 3, "Now Working", Yellow); if (akSt == 3) s.field (2, 21, 3, std::to_string (ldCount), White, -1, Align::Right); else s.text (2, 19, "\x91\x91\x92\x91\x94", White);
        drawKeys (s, { "\001AllOn", "---", "ConvLD", "---", "---" });
        return;
    }
    const auto* fs = hv ? &akai.parts[(size_t) pp].vols[(size_t) std::max (0, std::min ((int) akai.parts[(size_t) pp].vols.size() - 1, akVol))].files : nullptr;
    for (int i = 0; i < 15 && akTop + i < (int) pr.size() && fs; ++i)
    {
        const int idx = akTop + i, row = 8 + i; const bool h = f == 100 + idx;
        if (h) s.cellFill (row, 1, 29, 1, White);
        if (akMarks.count (idx)) s.text (row, 1, "\x90", h ? Blue : White);                    // check mark as in the other lists
        s.text (row, 3, (*fs)[(size_t) pr[(size_t) idx]].name, h ? Blue : idx == akCur ? Cyan : White);
    }
    drawKeys (s, { ! pr.empty() && (int) akMarks.size() == (int) pr.size() ? "\001AllOff" : "\001AllOn", "---", "ConvLD", "---", "---" });
    if (akSt == 1) { s.text (4, 1, "Load....", Cyan); drawLoadDialog (s); }                       // Confirmation as Load
}

bool Ui::akaiClick (int x, int y, int dir)
{
    akDone = 0;
    const int f = akaiFieldAt (x, y), k = keyAt (x, y);
    if (f == 1 || f == 2) { akaiStep (f, dir <= 0 ? -1 : 1); return true; }
    if (f >= 100) { const int i = f - 100; akCur = i; if (dir <= 0) { if (akMarks.count (i)) akMarks.erase (i); else akMarks.insert (i); } return true; }      // S1 (left) marks, right selects
    const int np = (int) akaiProgs().size();
    if (k == 0) { if ((int) akMarks.size() == np) akMarks.clear(); else for (int i = 0; i < np; ++i) akMarks.insert (i); return true; }
    if (k == 2) { akaiConvert(); return true; }
    return k >= 0;
}

void Ui::akaiConvert()
{
    akSt = 0;
    const auto pr = akaiProgs();
    std::vector<int> sel;
    for (int i : akMarks) if (i < (int) pr.size()) sel.push_back (pr[(size_t) i]);
    if (sel.empty() && akCur >= 0 && akCur < (int) pr.size()) sel.push_back (pr[(size_t) akCur]);   // manual: with nothing marked the program at the cursor is loaded
    if (sel.empty()) { dlgHead = "Can't Execute."; dlgHeadCol = 13; tsMsg = "     No Data"; svSt = SvSt::CantExec; return; }
    DiskVolume add; std::string err;
    if (akai.convertPrograms (akPart, akVol, sel, add, err) == 0) { dlgHead = "Can't Execute."; dlgHeadCol = 13; tsMsg = err; svSt = SvSt::CantExec; return; }
    akPend = std::move (add); akSt = 1;                                                       // as Load (user 14.12. 12:16): Confirmation "Clear Internal Memory Before Loading ?"
}

// Convert LD[A] run, as Disk Load (photos of Load): Yes = clear the memory first, No = add, Cancel; then "# File Scanning", "!!Now Working n" with the log of the loaded names
bool Ui::akLdClick (int x, int y, int dir)
{
    if (akSt == 1)
    {
        const int b = dir > 0 ? 0 : ldButton (x, y);
        if (b == 0) return true;
        if (b == 3) { akSt = 0; akPend = DiskVolume(); return true; }
        akStart (b == 1); return true;
    }
    if (akSt == 2 && dir > 0) { akSt = 0; akPend = DiskVolume(); ldLog.clear(); return true; }   // [EXIT] for Cancel while scanning
    return true;
}

void Ui::akStart (bool clear)
{
    akClear = clear; ldClear = clear;
    if (clear || ! memLoaded) ldIntSec = clear ? 363.8 : std::max (0.0, 363.8 - mem().usedSec);
    akScript.clear(); ldLog.clear(); ldCount = 0; akNext = 0; akMs = 0; ldFull = false; ldSkipped.clear();
    for (size_t p = 0; p < akPend.patchNames.size(); ++p)                                        // per program: its name, then the samples it uses (each sample once)
    {
        akScript.push_back ({ 0, akPend.patchNames[p], 0, 0.0, -1, -1 });
        std::set<int> seen;
        for (int16_t k : akPend.patchKey[p])
            if (k >= 0 && k < (int) akPend.partials.size())
                for (int z = 0; z < 4; ++z) { const int q = akPend.partials[(size_t) k].smp[z]; if (q >= 0 && seen.insert (q).second) akScript.push_back ({ 0, "  " + akPend.samples[(size_t) q].name, akPend.samples[(size_t) q].blocks, akPend.samples[(size_t) q].sec, 0, q }); }
    }
    const auto& pa = akai.parts[(size_t) std::max (0, std::min ((int) akai.parts.size() - 1, akPart))];
    ldVol = std::string (1, (char) ('A' + akPart)) + ":" + (pa.vols.empty() ? std::string() : pa.vols[(size_t) std::max (0, std::min ((int) pa.vols.size() - 1, akVol))].name);
    ldFile = 1; ldVols.assign (1, 0);
    ldLog.push_back (svHead ("# File Scanning")); ldLog.push_back (svHead ("# Program File"));
    ldLog.push_back ("#  <[EXIT] for Cancel>");
    akSt = 2;
}

bool Ui::akTick (int ms)
{
    if (akSt == 1) return false;
    akMs += ms;
    if (akSt == 2) {                                                          /* CD: no simulated wait (user 18.12. 17:16) */ akMs = 0; akSt = 3; if (! ldLog.empty()) ldLog.pop_back(); return true; }
    if (akNext >= akScript.size())
    {
        for (const auto& k : ldSkipped) if (k.second >= 0 && k.second < (int) akPend.samples.size()) { auto& sm = akPend.samples[(size_t) k.second]; sm.pcm.clear(); sm.haveBlocks = 0; sm.complete = false; }
        if (akClear || ! memLoaded) { if (! akClear && ! memLoaded) { memVol = mem(); } else memVol = DiskVolume(); memVol.hasMap = memVol.hasMap && ! akClear; memLoaded = true; }
        if (memVol.samples.empty() && memVol.patchKey.empty()) memVol = akPend; else appendVolume (memVol, akPend, 0);
        akPend = DiskVolume(); akSt = 0; akMs = 0; akMarks.clear(); akDone = 1; curPartial = 0;
        if (! memVol.hasMap || memVol.perfMaps.empty())                                          // no performance in the memory (cleared / empty): one performance with the converted patches on parts 1-16, channel = part (GUESS, user 14.12. 15:46: no sound, Display stuck on OmniOn)
        {
            DiskVolume::PerfMap m;
            for (int p = 0; p < 16; ++p) { m.patch[p] = p < (int) memVol.patchNames.size() ? p : -1; m.chan[p] = p + 1; m.level[p] = 127; memVol.partPatch[p] = m.patch[p]; memVol.partChan[p] = m.chan[p]; memVol.partLevel[p] = 127; }
            memVol.perfMaps.assign (1, m); memVol.perfNames.assign (1, "AKA:Convert Load"); memVol.nPerf = 1; memVol.hasMap = true;
            if (memVol.id.empty() && memVol.name.empty()) { memVol.id = "AKA"; memVol.name = "Convert Load    "; }
        }
        { curPerf = std::min (curPerf, (int) memVol.perfMaps.size() - 1); if (curPerf < 0) curPerf = 0; const auto& m = memVol.perfMaps[(size_t) curPerf];
          for (int p = 0; p < 16; ++p) { part[p] = PartSt(); part[p].patch = m.patch[p]; part[p].ch = std::max (1, m.chan[p]); cuOff[p] = m.chan[p] == 0; part[p].lev = m.level[p]; } }
        if (onSound) onSound (std::make_shared<const DiskVolume> (memVol));
        sendAllParts(); publishParts();
        if (onMemStore) onMemStore();
        return true;
    }
    const auto& ev = akScript[akNext];
    if (akMs < 3000 / std::max (1, (int) akScript.size())) return false;                     // CD: the whole load takes about 3 s (user 18.12. 17:25)                       // same pace as Load (user 14.12. 12:21: no simulated 8x slower Akai loading)
    akMs = 0; ++akNext;
    if (ev.blocks > 0 && (ldFull || ev.sec > ldIntSec + 1e-9)) { if (! ldFull) { ldFull = true; ldLog.push_back ("Error:Wave Memory Full"); } ldSkipped.insert ({ 0, ev.si }); return true; }
    ldLog.push_back (ev.text); ldCount += ev.blocks; ldIntSec = std::max (0.0, ldIntSec - ev.sec);
    return true;
}
} // namespace s760

namespace s760 {
const RolandHd* Ui::rolandAt (int id) const
{
    if (id < 0 || id > 6) return nullptr;
    CdDev d;
    if (onCd) { const CdDev c = onCd(); if (c.id == id && c.size > 0) d = c; }
    if (d.size == 0 && onHd) d = onHd (id);
    if (d.size == 0 || ! d.read)
    {
        if (rhdKey.count (id) && ! rhdKey[id].empty() && id == diskCd) { diskMarks = 0; diskTop = 0; }    // disc ejected: no marks left over (user 14.12. 16:57)
        rhdKey.erase (id); rhdOk[id] = false; return nullptr;
    }
    const std::string key = d.name + "/" + std::to_string (d.size);
    if (rhdKey[id] != key)
    {
        if (id == diskCd) { diskMarks = 0; diskTop = 0; }                                       // another disc / image: the marks of the old one are cleared (user 14.12. 16:57)
        rhdKey[id] = key; rhdOk[id] = rhd[id].open (d.read, d.size);
    }
    return rhdOk[id] ? &rhd[id] : nullptr;
}
} // namespace s760
