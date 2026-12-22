#pragma once
// S-760 user interface (CRT + mouse mode of the OP-760-1).  Foundation: frame, status line, tabs, title row,
// function keys, pull-down menus, Jump list, dialog box, pages "Perform Play 1", "Module Monitor", "Disk Load",
// all other pages show their title only.  Coordinates are 640x200 pixels.  No JUCE dependency.
#include <bitset>
#include "S760Screen.h"
#include "S760Disk.h"
#include "../Engine760/S760Engine.h"
#include "S760Rec.h"
#include "AkaiDisk.h"
#include "RolandHd.h"
#include <map>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace s760
{
class Ui
{
public:
    bool externalPointer = false;                                    // the host window draws the pointer cross (it reaches over the screen edge)
    Ui();
    void render (Screen& s) const;

    // dir: -1 left button, +1 right button.  Return true when the picture changed.
    bool mouseDown (int x, int y, int dir);
    long tsPosAt (int x) const;
    int tsZx = 0;                                       // Zoom X of the wave pages (Rule 5: like the Loop page, levels 1 / 3 / 6 / 13 words per column, Max = whole wave; manual Adv. 3-67: 5 levels)
    bool tsXAt (int x, int y) const; void tsXStep (int dir);
    void trLabelBar (Screen& s, int row) const;
    bool opBoxAt (int x, int y) const;                  // the wave box of Comp/Expand, D.Filter, Rate Convert (capture 13.12. 13:52: violet outer frame, "Play/---")
    int wgFieldAt (int x, int y) const; void wgStep (int f, int dir, int n);   // W.Graph row 13: 1 = value of the edited point, 2 = D (data of the point, manual Adv. 3-66: "editing this value rewrites the wave")
    bool tsLike() const { return pageId == "TimeStretch" || pageId == "Truncate" || pageId == "AreaErase" || pageId == "CutSplice" || pageId == "BitConvert" || ((pageId == "Insert" || pageId == "Mixing" || pageId == "Combine") && tsSearch); }
    int inTarget = 0; int inSel1 = 0, inSel2 = 0;                       // Insert / Mixing / Combine W.Graph: target 0 Source1, 1 Source2 (capture 13.12. 11:40: "Target Source1"); selected point of each source
    struct WGeoW { int ov0, ov1, pb0, pb1, st0, st1, lb0, lb1, in0, in1, cen, up, dn, thick; };   // boxes of the enlarged view (W.Graph): Time Stretch (capture 12.12. 13:14) / Insert, Mixing, Combine (captures 13.12. 11:40-11:46)
    WGeoW wgw() const;
    int loopSampleBase() const;   // pages with the Time Stretch wave area (Rule 5)
    long& wF() const; long& wT() const; int& wS() const;                // From / To / selected point of the page (Time Stretch: tsFrom / tsTo / tsSel)
    struct WaveGeo { int kind, ov0, ov1, pb0, pb1, st0, st1, lb0, lb1, in0, in1, cen, up, dn; double cols; };   // boxes of the wave area: kind 0 Time Stretch (photo f27fb15c), 1 Truncate / Cut & Splice / Area Erase (photo 5af9e451), 2 Bit Convert (photo 4bd2e4eb); [a, b) rows
    WaveGeo wg() const;
    void drawTsWave (Screen& s, const DiskVolume::Smp* sm, double kStrip) const;
    int plSmp = -1, plGrp = -1; bool plInBar = false;                    // Insert / Mixing / Combine: sample and group (0 Source1, 1 Source2) that is played (zone 15), bar = play bar above the strip
    bool inWaveLike() const { return pageId == "Insert" || pageId == "Mixing" || pageId == "Combine"; }
    int inZone (int x, int y, int& g) const;                            // 0 overview, 1 play bar, 2 strip, 3 left box; g = group; -1 none
    void inPlay (int g, bool bar, int x, int y);
    bool tsDrag = false; long tsAnc = 0, tsDa = 0, tsDb = 0, tsAa = 0, tsAb = 0; bool tsHas = false, tsPlH = false; long tsTime = -1; bool tsDetWin (long& start, long& stride) const;
    bool mouseMove (int x, int y);
    bool mouseUp();                                  // releases a note played on the keyboard
    std::function<void (int ch, int note, bool on)> onNote;   // keyboard on the screen is playable (channel 0-15 of the selected part, MIDI note, on / off)
    std::function<void (std::shared_ptr<const DiskVolume>)> onSound;      // a floppy was loaded: its sounds go to the S-760 engine
    std::function<int (int)> voiceCount;                                  // Module Monitor: sounding voices on a MIDI channel 0-15 (host reads the engine)
    std::function<void (std::shared_ptr<const PreviewCmd>)> onPreview;    // Loop & Smoothing play boxes: sound of the listening player
    std::function<void (const PartCfg*)> onParts;
    std::function<void (const Globals&)> onGlobals;                       // master tune / level, Perform EQ, MIDI Filter -> S-760 engine
    void syncEngine() const;
    void monitorOf (int& kind, int& idx) const;                           // shown patch / partial / sample that has to sound (user rule 16.12.)                                              // called with every frame: hands changed globals / part key ranges to the engine
    mutable Globals lastGlob; mutable bool globSent = false; mutable int lastRange[16][4] = {}; mutable int lastMon[2] = { -9, -9 };                         // part table (16 entries) changed: patch / channel / level / pan / output
    std::function<void (const uint8_t*, int)> onMidi;         // Program Change / Control Change when a part is edited with the mouse (host: MIDI out, thru, sound engine)
    std::function<bool (int ch, int note)> heldExt;           // host: is this note held on that channel (MIDI in) -> lights the on-screen key
    bool midiIn (const uint8_t* m, int n);                    // host MIDI: Program Change / volume / pan of the part on that channel (no echo)
    bool wheel (int x, int y, int n);
    int holdDir (int x, int y, int dir) const;        // +-1 when a held mouse button repeats the change of a value field                         // n > 0: Inc, n < 0: Dec (Perform Play part fields)
    void sendAllParts();                                      // Program Change, volume and pan of all parts (after loading a disk)
    void publishParts();                                      // part table to the S-760 engine (onParts)
    bool mouseLeave();
    bool hidesPointer() const;
    mutable std::vector<std::string> shownKeys;                      // labels of the key row drawn last (greyed keys "---" do not react to the mouse)
    bool keyLive (int k) const { return k >= 0 && k < (int) shownKeys.size() && shownKeys[(size_t) k] != "---" && shownKeys[(size_t) k] != "\002---"; }
    bool tabLive() const { return ! (pageId == "LoopSmooth" && lsWide) && ! (pageId == "Sampling" && sampSt != SampSt::Idle) && ! svDialog() && ! selPatch; }                                       // pointer over a tab, a key, a title button or a menu entry: the highlighted entry replaces the cross
    bool tick (int ms);                                       // animation of Disk Save (formatting / working)

    const std::string& page() const { return pageId; }
    bool tabMenuOpen (int& tab) const { if (overlay != Overlay::TabMenu) return false; tab = menuTab; return true; }   // the page menu of a tab is open (for the MIDI link: the S-760 follows)
    static int menuItems (int tab) { return tab >= 0 && tab < (int) menus().size() ? (int) menus()[(size_t) tab].items.size() : 0; }   // entries of the page menu of a tab
    static bool menuPos (const std::string& id, int& tab, int& item, int& count);   // page of a Mode menu (tab 0-5 = Perform .. System, item, number of items); false for pages that are not in a menu
    void setPage (const std::string& id);
    bool menuOpen() const { return overlay != Overlay::None; }
    std::string statusButtons() const;               // right hand field of the status line: function of the left / right mouse button here
    std::string title() const;

    // demo content of the Patch Split page (the real data come later; the standalone starts empty)
    void setSplitDemo (bool on) { splitDemo = on; }       // demo content of Patch Split and Perform Play 1

    // Load IMG: the standalone hands over a disk image (.IMG / .OUT) as the floppy in the drive FDD; Save IMG writes it back
    std::function<void (int)> onSystem;              // start screen: 0 = the S-550 line was clicked (host switches to the S-550 screen), 1 = S-760
    std::function<void()> onOpenImage;               // ask the host for a file (Finder dialog)
    std::function<void()> onOpenWave;                // Load Wave (emulator page, like the S-550 "DISK-Load Wave"): ask the host for an audio file; the host answers with setWave
    // the decoded audio file: one or two channels (-1..1) at its own rate; ok = false: name is the error text
    void setWave (bool ok, const std::string& name, std::vector<std::vector<float>> ch, double rate);
    struct CdDev { int id = -1, disc = -1; std::string name; uint64_t size = 0; AkaiDisk::Reader read; };   // ISO image in the CD-ROM drive of the host (Options), read in parts
    std::function<CdDev()> onCd;
    std::function<void (int)> onCdDisc;                // six-disk CD-ROM changer: disk 0-5 chosen with "[n]" in Select Drive (manual Adv. p.5-14)
    int cdDiscAt (int x, int y) const;
    int brkAt (int x, int y) const;                    // Select Drive: drive 0-7 whose bracket field is under the pointer                 // Select Drive: row of the CD-ROM drive when the pointer is on its "[n]", else -1
    std::function<CdDev (int)> onHd;
    std::function<bool (int id, uint64_t offset, const uint8_t* data, size_t n)> onHdWrite;   // host: Disk Save writes directly into the S-760 hard disk image of SCSI ID id (18.12.)                 // S-760 hard disk image on SCSI ID 0-6 (Options, section S-760): name = file name, read in parts (size 0 = none)
    // non-volatile internal memory (user 12.12.): what was loaded stays after a restart; only Load with "clear memory" replaces it
    std::string sysBackup;                             // serialized backup ("" = never saved: the defaults)
    std::string sysText() const;                       // the System PRM / SCSI / MIDI parameters as text (key=value;)
    bool sysFromText (const std::string& t);
    std::function<void (const std::string&)> onSysSave; // host: write the backup to its file
    std::function<void()> onMemStore;                // the internal memory was replaced / extended by a Load: the host saves memoryImage() now
    bool memPersistent() const;                      // there is something in the internal memory worth keeping
    std::vector<uint8_t> memoryImage() const;        // the internal memory as a file image (empty: nothing to keep)
    bool restoreMemory (const std::vector<uint8_t>& img);   // start: the saved memory comes back (sounds go to the engine)
    uint64_t memStamp() const;                       // changes whenever the internal memory changes (host: save edits from time to time)
    std::function<void (const std::string& suggested, const std::vector<uint8_t>&)> onSaveImage;
    void setFloppy (const std::string& fileName, std::vector<uint8_t> bytes);   // result of the file dialog; sets the message on failure
    void setImageMessage (const std::string& msg, bool error) { imgMsg = msg; imgMsgErr = error; imgMsgMs = 0; }
    bool hasFloppy() const { return floppy.ok; }
    std::function<void (int keyCode)> onPanelKey;      // remote mode: every function key click is also reported as a panel key code of Midi760/Sysex760.h (F1 = 0x0107 ... F5 = 0x010b)
    const Floppy& floppyView() const { return floppy; }                       // for the MIDI link (SysEx pull / push of the volume)
    const DiskVolume* memoryView() const { return partOk() ? &mem() : nullptr; }
    DiskVolume* memoryEdit() { return partOk() ? &mem() : nullptr; }
    void startBoot() { bootStage = 1; }               // the start-up pictures of the real S-760; a click goes on to the next one
    int bootPage() const { return bootStage; }
    bool asciiOpen() const { return ascii; }
    bool selectOpen() const { return selSample || selPatch; }
    static constexpr int kSpecialKey = 0x1000;       // added to the code of an editing key (arrows, Home, End, Delete) by key()
    bool wantsKeys() const { return ascii || selSample || selPatch; }
    bool key (int code);                              // computer keyboard: types into the ASCII Keyboard (Esc, Return, BS, Del, arrows, characters)
    const std::string& sampleName() const { return sampName; }
    int selectedChannel() const { return kbCh() + 1; }   // MIDI channel (1-16) of the selected part on Perform Play 1
    const Floppy& disk() const { return floppy; }

    // for tests
    int hoverItem() const { return hoverIdx; }

    Recorder recLocal; Recorder* rec = &recLocal;     // the host sets rec to the recorder fed by the audio thread
    double hostRateHz = 44100.0;                      // sample rate of the host
private:
    enum class Overlay { None, TabMenu, Jump, Mark, SelectDrive, FileInfo, VolInfo, SoloMute, PartMap, SelectTarget, SelectVolId, Init, Cmd };
    struct PageDef { const char* id; const char* title; int tab; const char* first; };
    struct MenuDef { int tab; const char* title; int col, cols; std::vector<std::pair<const char*, const char*>> items; };   // item text, page id
    static const std::vector<PageDef>& pages();
    static const std::vector<MenuDef>& menus();
    static const std::vector<std::pair<const char*, const char*>>& jumpItems();      // factory list of the Jump window
    std::vector<std::pair<std::string, std::string>> jumpList;      // the 10 Jump entries (name, page id); Mark overwrites one (system parameter)
    int markAsk = -1;                                               // Mark: entry waiting for "Overwrite ?" (Yes / No), -1 none
    int markButton (int x, int y) const;                            // 1 Yes, 2 No, 0 none
    std::string markName() const;                                   // name of the current page in the Jump list ("*" for patch / partial pages, GUESS)
    const PageDef* def() const;
    int tabAt (int x, int y) const;
    int fieldAt (int x, int y) const;                // title row: 0 Pform, 1 Mark, 2 Jump, 3 Com
    bool menuRect (int& x, int& y, int& w, int& h) const;
    int itemAt (int x, int y) const;
    int keyAt (int x, int y) const;                  // function key 0-4 (-1 none)
    bool onKeyboard (int x, int y) const;
    int noteAt (int x, int y) const;                 // MIDI note under the keyboard pixel, -1 none
    void go (const std::string& id);

    void drawFrame (Screen& s) const;
    void drawMenu (Screen& s) const;
    void drawPerformPlay (Screen& s) const;
    void drawPerformHeader (Screen& s) const;
    void drawPerformFooter (Screen& s) const;
    void drawListenDelete (Screen& s) const;
    void drawMidiFilter (Screen& s) const;
    void drawPerformEQ (Screen& s) const;
    void drawOsPage (Screen& s) const;
    void drawModuleMonitor (Screen& s) const;
    void drawDiskLoad (Screen& s) const;
    void drawDiskSys (Screen& s) const;              // Save System / Optimize / Convert LD[S] (OS records 0x97710, 0x8dfea, 0x96364; manual Advanced p.3-85..3-89)
    bool diskSysClick (int x, int y, int dir);
    // Convert LD[A]: Akai S1000/S3000 CD-ROM (supplemental manual p.10, OS record 0x9647c "Convert LD[A]"): Part A-I, Volm, programs, F1 AllOn, F3 ConvLD
    bool akaiOn() const;                             // current drive = the CD with an Akai disc (opens / re-opens the image when the disc changed)
    void drawAkai (Screen& s) const;
    bool akaiClick (int x, int y, int dir);
    int akaiFieldAt (int x, int y) const;            // 1 Part, 2 Volm, 100 + list row
    void akaiStep (int f, int dir);
    std::vector<int> akaiProgs() const;              // indices of the programs of the current volume
    void akaiConvert();
    const RolandHd* rolandAt (int id) const;        // Roland S-760/S-770 hard disk or CD (SCSI ID 0-6) of the Options, nullptr = none / other format
    mutable std::map<int, RolandHd> rhd; mutable std::map<int, std::string> rhdKey; mutable std::map<int, bool> rhdOk;
    int ldHd = -1;                                   // Load from a Roland hard disk / CD: its SCSI ID (-1 = floppy image)
    std::vector<DiskVolume> ldHdVols;                // the marked volumes, read when Load starts
    mutable AkaiDisk akai; mutable std::string akaiKey; mutable bool akaiOk = false;
    mutable int akPart = 0, akVol = 0, akTop = 0, akCur = -1; int akDone = 0; mutable std::set<int> akMarks;   // mutable: reset when the disc changes (user 14.12. 16:57)   // akDone: "Complete" in the message line
    int optMarks = 0, cvTg = 0;                      // Optimize: marked options (bit 0 Sort, bit 1 Time); Convert Load: target 0 Pach, 1 Tone
    void drawPatchSplit (Screen& s) const;
    void drawKeyboard (Screen& s) const;
    void drawKeyRow (Screen& s) const;
    void drawKeys (Screen& s, const std::vector<std::string>& labels) const;
    static std::string noteName (int note);

    std::string pageId = "PerfPlay1";
    Overlay overlay = Overlay::None;
    int menuTab = -1;
    int hoverIdx = -1, hoverTab = -1, hoverField = -1, hoverKey = -1;
    int mx = -1, my = -1;
    int heldNote = -1;                               // key held with the mouse
    bool hasKeyboard() const;
    void releaseNote();
    bool splitDemo = false;
    bool kbdOn = true;                                    // Perform Play 1: F1 toggles keyboard (KbdOn) / 16 part rows (KbdOff)
    int lastItem[7] = { 0, 0, 0, 0, 0, 0, 0 };       // each menu remembers the item chosen last (red bar)
    int menuCur = -1;                                // current item of the open menu (red, bullet)
    // Command menu (Com button, tab 6 of menus()) and the Initialize list (captures 12.12. 14:12-14:23, manual Advanced p.5-2..5-4)
    bool comLive() const; bool titleDim() const;                            // the Com button of the title row can be used on this page
    int initCmd = 0; bool initAsk = false;                                  // Com: 0 Initialize, 1 Copy, 2 Delete (same list, manual Advanced p.5-2); Delete asks "Are you sure?"
    void copyExec(); void deleteExec();
    int initTg = 7, initTop = 0, initCur = 0; std::bitset<512> initMarks; bool initVolInfo = false;      // target (0 Volm .. 7 PfPM, kTgCode), first shown row, cursor row, check marks
    struct InitRow { bool named = false; std::string id, name; double sec = 0; int pg = 0; };
    int initCount() const;                           // rows of the list for the target (64 Performances, 128 Patches, 255 Partials, 512 Samples, 1 Volume)
    InitRow initRow (int i) const;
    void initExec();                                 // F3 Initial: the marked rows (none marked: the cursor row) are initialized
    void initRecalc();
    void drawInit (Screen& s) const;                               // used time / free time after a change
    // Load IMG / floppy
    Floppy floppy;
    // Perform EQ page (values from the S-760 MIDI Implementation, table 2-1): gains -12..+12 dB, H.F / L.F 25 steps each, controller numbers 1-95, control channel (0 = Off)
    int eqHf[8] = { 12, 12, 12, 12, 12, 12, 12, 12 }, eqHg[8] = {}, eqLf[8] = { 12, 12, 12, 12, 12, 12, 12, 12 }, eqLg[8] = {};      // H.F / L.F: index 0-24 into the value tables of the MIDI implementation (12 = 6.0K / 120 Hz)
    int eqCtl[8][4] = { { 78, 24, 70, 16 }, { 79, 25, 71, 17 }, { 80, 26, 72, 18 }, { 81, 27, 73, 19 }, { 82, 28, 74, 20 }, { 83, 29, 75, 21 }, { 84, 30, 76, 22 }, { 85, 31, 77, 23 } };
    // MIDI Filter page: row (Prog, Bend, Mod, Hold, A.T, Vol, Pan, P.L, Vel) x channel 1-16; 0 = "-", Prog..Hold/Vol: 1 = ring (passes), A.T 1 = C, 2 = P, Pan 1 = C, 2 = D, P.L 1 = ring, Vel 1-7 = velocity curve type
    int mfv[9][16] = { { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
                       { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, { 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2 }, {}, {} };
    // Perform Utility page 1 = Channel Converter (Advanced p.5-6): channel of the 32 parts (0 = Off), MIDI Control Channel, converter source -> destination
    bool cuOff[32] = { false, false, false, false, false, false, false, false, false, false, false, false, false, false, false, false, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true };
    int cuV[32] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };
    int cuCtl = 1, cuSrc = 1, cuDst = 1;
    int cuChan (int p) const;                        // channel of a part 1-16, 0 = Off
    void cuSetChan (int p, int v);
    int cuFieldAt (int x, int y) const;              // 0-31 part channel, 32 control channel, 33 converter source, 34 destination, 35 page, -1 none
    bool cuEdit (int id, int dir);
    void cuExec();
    void cuSort();
    void drawChannelConv (Screen& s) const;
    void drawPageBox (Screen& s, int page, bool hov) const;
    // Perform Utility page 2 = Copy MIDI Filter / Equalizer (Advanced p.5-6)
    bool cmMark[2] = { false, false };               // marked parameters: 1 MIDI Filter, 2 EQ
    // MIDI Filter and EQ belong to a Performance (MIDI Impl. Table 2 / 2-1): kept per performance while the memory stays (not on the disk image yet)
    struct PerfX { int mf[9][16]; int hf[8], hg[8], lf[8], lg[8]; };
    std::map<int, PerfX> perfX;
    PerfX perfXNow() const;
    static const PerfX& perfXDef();
    void perfXSet (const PerfX& x, bool mf, bool eq);
    void cmCopy();                                    // F3 Copy of Copy MIDI/EQ
    bool modMonPageAt (int x, int y) const;
    // MIDI Monitor (Perform > Monitor page 2)
    std::vector<uint8_t> mmLast;                        // last message
    int mmGrid[209]; int mmPos = 0;                     // display 11 rows x 19 bytes (-1 = empty); wraps around, a row is blanked when the pointer enters it (photo)
    void mmClear();
    int mmCh = 1, mmTrig = 0;                           // channel 1-16 / 17 = All, trigger 0..7 (Note Off .. Sys.Com&Ex)
    bool mmRtm = false, mmWait = false, mmRun = true;   // realtime messages, "Waiting for Trigger", capturing
    int mmFieldAt (int x, int y) const;                 // 0 Ch, 1 Trigger, 2 RTM, 3 page box
    bool mmEdit (int id, int dir);
    void mmFeed (const uint8_t* m, int n);
    void drawMidiMonitor (Screen& s) const;
    // Quick Load (Perform > Quick Load) and Q-Load Select
    struct QlEntry { std::string id, name, time; int scsi = -1; bool used = false; };
    std::vector<QlEntry> qlList[3];                     // Volume / Perform / Patch list, 32 entries each (system parameter)
    int qlTarget = 0, qlCur = 0, qsRow = 0;             // target 0-2, cursor row, row that Q-Load Select fills
    uint32_t qlMark[3] = { 0, 0, 0 };
    int qlRowAt (int x, int y) const;                   // list row 0-15 or -1
    bool qlTargetAt (int x, int y) const;
    int qsDrive() const;                                // index into driveList() of Q-Load Select
    std::vector<QlEntry> qsEntries() const;             // sounds of the current drive for the target
    void qlSort();
    void qlDelete();
    void qlLoad();                                    // F3 Load (manual Adv. p.3-8 / 6-3): the sound at the cursor (or the marked ones) into internal memory, no clearing
    bool qlFind (const QlEntry& e, int target, DiskVolume& out) const;   // the registered sound on its drive (Roland HD / CD by SCSI ID, else the IMG file)
    std::string qlMsg; int qlMsgMs = 0;
    void qlInit();
    void drawQuickLoad (Screen& s) const;
    void drawQLoadSel (Screen& s) const;
    bool cmAll = false, cmDone = false;                              // key label: AllOn -> AllOff after F1 (photo: label stays AllOn when the items were marked one by one)
    int cmDst = 1;                                   // Copy to: 1-64, 65 = All
    int cmFieldAt (int x, int y) const;              // 0/1 parameter, 2 Copy to value, 3 page field, -1 none
    bool cmEdit (int id, int dir);
    void drawCopyMidiEQ (Screen& s) const;
    bool dlIgn[32] = {}, dlCh[16] = {};              // Listen Delete: checked (ignored) parts / MIDI channels
    bool dlAll = false;                              // key label AllOn / AllOff = what the last F1 did
    bool dlRun = false, dlBlink = true; int dlInfo = -1, dlMs = 0;       // Start / Stop; "Wait for Note On" message (blinks, guessed); part of the last note heard
    int dlAt (int x, int y) const;                   // item under the pixel: 0-31 part, 32-47 MIDI channel, -1 none
    bool dlAllChecked() const;
    void dlAllSet (bool on);
    bool dlPoll();                                   // while running: looks for a note on a part / channel that is not ignored
    // Listen Delete flow (manual Adv. p.5-5 / 6-5, Supplemental p.9): 0 idle, 1 running (Wait / Now logging), 2 stopped (F1 GoOn / F2 Cancel / F3 Exec),
    // 3 "Target Patch" (F1 All / F2 Sounded / F3 Cancel), 4 Ver.2 "Delete Partials and Samples ?" (F1 Yes / F3 No), 5 "Complete" (GUESS)
    int dlSt = 0, dlTarget = 0, dlDoneMs = 0;
    std::vector<std::array<bool, 88>> dlLog;          // per patch: keys that got a Note On while logging
    void dlLogNote (int ch0, int note);              // ch0 0-15
    void dlExec (bool del);
    int mfFieldAt (int x, int y) const;                // field under the pixel: row * 17 + channel (16 = All), -1 none
    bool mfEdit (int id, int dir);
    int eqCh = 0;
    bool eqStereo = false, eqpBypass = false;           // F1 Indivi / Stereo, F2 EQ On / Bypass
    int eqFieldAt (int x, int y) const;                // value field under the pixel: 0-31 left block (row*4 + column), 32-63 right block, 64 control channel, -1 none
    bool eqEdit (int id, int dir);
    bool smSolo[32] = {}, smMute[32] = {};            // Sol/Mut dialog of Perform Play 1: solo / mute switch of the 32 parts
    bool smEff (int p) const;                         // part p is silent (muted, or another part is solo)
    void smSet (int item, int how);                   // item: 2*part = S, 2*part+1 = M, 64-67 = All of column 0-3; how 0 toggle
    int smPartAt (int x, int y) const;
    int pmPartAt (int x, int y) const;                // Part Map dialog: part of the row block under the pixel, -1 none                // part of the S/M cell under the pixel, -1 none
    struct PartSt { int patch = -1, ch = 1, lev = 127, pan = 0, out = 0; } part[16];
    static std::string timeStr (double sec);          // "21,9" (truncated to 0.1 s, comma)
    int pcOf (int patch) const;                       // program change number of a patch
    std::string chanStr (int p) const;               // channel shown in Perform Play ("--" = MIDI Ch Off)
    int outMax() const { return 11; }   // Perform Play 1 (patch index -1 = Off)
    bool editPart (int p, int field, int dir);       // field 0 Ch, 1 patch, 2 Lev, 3 Pan, 4 Out; dir -1 Dec / +1 Inc
    int partField (int x) const;                     // field under x (-1 none)
    int heldCh = 0;                                  // channel of the note held with the mouse
    int kbCh() const;                                // channel of the on-screen keyboard (selected part, else 1)
    int hovPart = -1;                                // part row under the mouse (Play page: marked, edited directly)
    int selPart = -1;                                // part with the cursor on Perform Play 1 (plays on the on-screen keyboard)
    int playCount() const;
    bool partsOn() const;
    bool onDisplayPart (int x, int y) const;
    void stepDisplayPart (int dir);                           // parts filled from the loaded floppy (patch i -> part i+1, MIDI channel i+1)
    std::string playName (int part) const;
    int playChan (int part) const;                   // MIDI channel of a part
    std::string imgMsg; bool imgMsgErr = false; int imgMsgMs = 0;
    std::string wvFile, wvName, wvMsg; bool wvMsgErr = false;       // Load Wave: file, name of the new sounds, message
    std::vector<std::vector<float>> wvCh; double wvRate = 44100;     // decoded channels
    int wvFreq = 0, wvKey = 60, wvLoop = 2; bool wvStereo = true, wvNorm = true; bool wvMkPartial = true, wvMkPatch = true; std::string wvPartName, wvPatchName; bool wvAsk = false, wvDone = false; int wvDoneMs = 0;   // Load Wave: also make a partial / a patch   // 44.1 / 22.05 kHz, original key, loop mode (kLoopModes, 2 = OneShot)
    struct Drv; struct InfoLine;
    std::vector<Drv> driveList() const;              // HD0-HD6, ME7, FDD (demo) or just FDD
    std::vector<int> availDrives() const;
    std::vector<InfoLine> infoLines (int file, int& nVol, int& nPerf, int& nPatch) const;
    void drawLoadImg (Screen& s) const;
    void drawLoadWave (Screen& s) const;
    int wvRowAt (int x, int y) const;                // Load Wave: field row 8-13 under the mouse (-1 = none)
    bool wvClick (int x, int y, int dir);
    void wvImport();
    struct WvPlan { int nch = 0, slot = 0, partial = 0, patch = 0; long words = 0; double need = 0, free = 0; };
    WvPlan wvPlan() const;
    void drawSampleExtras (Screen& s) const;
    void drawTruncate (Screen& s) const;
    void drawSampHead (Screen& s) const;
    void drawSampleOp (Screen& s) const;
    bool isSampleOpPage() const;                       // Sample > Truncate (From / To / Fade, wave boxes; measured on a photo of the real unit, 03.12.)
    void drawAscii (Screen& s) const;                 // ASCII Keyboard dialog (name entry)
    bool asciiClick (int x, int y, int dir);
    bool asciiKey (int code);
    bool asciiKeyRaw (int code);
    bool selSample = false; int selTop = 0; int selCur = -1; bool selSort = false;     // "Select Sample" dialog (New): list of the samples, Blank, SortABC
    void drawSelectSample (Screen& s) const;
    bool selectClick (int x, int y, int dir);
    std::vector<int> selOrder() const;                // sample indices as listed (original order or sorted by name)
    bool asciiOw = false;                             // [O.W]: overwrite instead of insert
    // "Select Patch" (cyan D symbol of a part on Perform Play): list of the patches, Off, SortABC, SortPG#, Renum
    bool selPatch = false; int patTop = 0, patCur = -1, patPart = -1, patSort = 0;      // patSort: 0 as stored, 1 by name, 2 by program number
    int idHot = -1;                                    // Select Volume ID: list entry under the cursor (Make starts with it)
    // List/Name switch (file symbol) on all other pages (manual OP-760-1 p.3-4 / 4-4): 1 Performance, 2 Patch, 3 Partial, 4 Sample with a target; arg = target
    int symKind (int x, int y, int& arg, int& sx, int& sy) const;
    bool symClick (int x, int y, int dir);
    int ptFor = 0;                                     // Select Partial (patPart == -4): 0 = partial of the Partial pages, 1 = Partial Select of the Patch Split note
    int smpFor = -1;                                   // Select Sample with a target: 0-3 SMT slot of the partial, 10 / 11 Source1 / Source2, 20 Sample Dump Source; -1 = the usual sample line
    static constexpr int kPtSlots = 255;               // partial positions (manual: 255 Partials)
    int patNameIdx = -1;                               // >= 0: the ASCII keyboard edits the name of this patch
    static constexpr int kPerfSlots = 64;              // performance positions (disk image: 64 records of 0x100 bytes from 0x4e00)
    static constexpr int kPatSlots = 128;              // patch positions (the disk image has room for 128 patch records)
    void drawSelectPatch (Screen& s) const;
    bool patchClick (int x, int y, int dir);
    std::vector<int> patOrder() const;                // patch indices as listed
    double patchSec (int pi) const;
    double blkSec (const std::set<int>& sm) const;
    double volSec() const;                   // sample time the patch uses (each sample counted once)
    int patchCount() const { return (memLoaded || (floppy.ok && ! floppy.volumes.empty())) ? (int) mem().patchNames.size() : 0; }
    int onPartSym (int x, int y) const { return pageId == "PerfPlay1" && overlay == Overlay::None && ! ascii && ! selSample && ! selPatch && ! svDialog() && x >= 0 && x < kCellW && y >= 7 * kCellH && y < (7 + (kbdOn ? 8 : 16)) * kCellH ? y / kCellH - 7 + topPart() : -1; }
    int ppPage = 1;                                                     // Perform Play 1-6 (Supplemental Manual p.12: the squares of the bar below Master Level select the page; OS records 0xa707a..0xaa028)
    int ppLP[16], ppUP[16], ppLW[16], ppUW[16];                         // page 6: key range / fade width of each part (manual Advanced p.3-3; not on the disk image yet; the engine plays only inside the range, 15.12.)
    int ppBarAt (int x, int y) const;                                   // square of the page bar under the mouse (0-5) or -1
    int ppField (int x) const;                                          // pages 2-6: value column under the mouse (0-3) or -1
    bool ppEdit (int p, int f, int dir);                                // pages 2-6: Dec/Inc of a patch value of the part (page 6: part key range)
    std::string ppValue (int p, int f) const;
    int partTop = 0;                                                    // first part shown on Perform Play 1 (user 11.12.: the part number can be changed; manual Advanced p.3-2 "Part: select the part display")
    int topPart() const { return std::max (0, std::min (16 - (kbdOn ? 8 : 16), partTop)); }
    bool onPartNum (int x, int y) const { return pageId == "PerfPlay1" && overlay == Overlay::None && partsOn() && ! ascii && ! selSample && ! selPatch && x >= kCellW && x < 3 * kCellW && y >= 7 * kCellH && y < (7 + (kbdOn ? 8 : 16)) * kCellH; }   // the cyan D symbol of a part: opens the patch list
    void drawBoot (Screen& s) const;
    static int bootLine (int x, int y) { return x >= 152 && x < 152 + 21 * kCellW && y >= 75 && y < 75 + 4 * 8 ? (y - 75) / 8 : -1; }   // line of the four system entries under the pointer (-1 none)
    enum class SampSt { Idle, Armed, Working, Done };
    SampSt sampSt = SampSt::Idle;                     // Sampling page: New -> Ready -> Start -> (Working) -> Done
    std::string sampName;                             // "" = no sample yet
    bool ascii = false; std::string asciiBuf; int asciiCur = 0;
    // ---- Sampling (records the host input): settings of the Sampling page
    int smpMono = 0, smpKey = 60, smpFreq = 1, smpTimeT = 0, smpPreH = 0, smpNormOff = 1, smpType = 0, smpSrc = 0, smpThr = 0, smpAtt = 4;   // Mode, Orig Key, Freq idx, Time (1/10 s), Pre-Trig (1/100 s), Normalize, Type, Source, Threshold, Digital ATT idx
    bool smpTimeMax = true, smpMon = false; int eqBypass = 0;
    int eqHF[2] = { 11, 11 }, eqHG[2] = { 0, 0 }, eqLF[2] = { 9, 9 }, eqLG[2] = { 0, 0 };
    bool blankMem = false;                            // the memory was created by sampling (no disk): the "floppy" holds only a blank volume
    bool diskOk() const { return floppy.ok && ! blankMem; }
    bool tickMain (int ms);
    bool initialLoad();                               // SCSI page Initial Drive / Volume: load at start (GUESS PG# mapping)
    int smpMaxTenths() const;
    double smpCost() const;                           // memory used per second of sampling time, in seconds of 44.1 kHz mono
    int smpTimeEff() const;                           // Time in 1/10 s as it is used (the maximum while it was not edited)
    int smpSel = 103;                                 // selected field of the Sampling page (highlighted row)
    void smpClampTime();
    bool smpArm();                                    // Ready: arms the recorder
    bool smpPoll();                                   // finished take -> sample; true when the picture changed
    void smpStore (Recorder::Take& tk);
    void smpUndo();
    void ensureMem();
    struct StoreMark { int partialAt = -1; int nSamples = 0, nPartials = 0, nSampleCnt = 0, nPartialCnt = 0; size_t memWords = 0, haveBlocks = 0; double used = 0, ld = 0; bool valid = false; int slot0 = 0, nSlots = 0; std::vector<std::pair<int, DiskVolume::Smp>> replaced; } lastStore;
    std::vector<float> waveMin[2], waveMax[2];        // display of the last take (520 columns)
    std::string smpMsg; bool smpLoopOneShot = true;
    int smpMarkX[2] = { -1, -1 }, smpAutoA = 0, smpAutoB = 0, smpPointSel = 0; void smpApplyPoint();
    int smpMarks = 0, smpPkL = 0, smpPkR = 0, smpPkAge = 0, smpSpanA = 0, smpSpanB = 0, smpAnim = 0, smpLastAnim = -1, smpLastPkL = -1, smpLastPkR = -1; int smpLitL = -1, smpLitR = -1, smpLastSt = -1, smpLastEl = -1;
    void drawMeters (Screen& s) const;
    bool quickSamp = false; std::string quickBack;    // Sampling page opened from a Quick Sampling page (F1 Smpling): title **Sampling**, Muted, Exit goes back
    bool isQuickSampling() const { return quickSamp; }
    bool pageIdIs (const std::string& id) const { return pageId == id; }
    struct SysPrm                                      // System Parameter 1/2 (photos of a real S-760); ids 200-229 of envFieldAt/envRef
    {
        int freq = 1, tune = 0, level = 127, lcd = 0, outMode = 0, assign = 1, booster = 0, timeDisp = 1, recover = 1, contPan = 0, analogMon = 0;    // freq 0:48 1:44.1 2:32 kHz, booster 0:-6 1:0 2:+6 3:+12
        int pvNote[4] = { 60, 60, 60, 60 }, pvVel[4] = { 127, 127, 127, 127 }, pvMode = 0, controller = 1, ctrlSet = 1;
        int ctlCh = 0, ctlMode = 1, thru = 0, devId = 1, exRx = 1, interval = 0, srcSmp = 0;                    // MIDI page: ctlCh 0 Off / 1-16, ctlMode 0 Perf Only / 1 Perf/Vol, interval 0 All / 1-8 = 16..128
        int eqCc[8][4] = { { 78, 24, 70, 16 }, { 79, 25, 71, 17 }, { 80, 26, 72, 18 }, { 81, 27, 73, 19 }, { 82, 28, 74, 20 }, { 83, 29, 75, 21 }, { 84, 30, 76, 22 }, { 85, 31, 77, 23 } };       // control numbers H.F / H.G / L.F / L.G of EQ 1-8
        int vidMark = 0, vidCur = 0; std::string vid;                                                           // Volume ID page: marked kinds (bit 0 Volume .. 4 Sample), kind at the cursor, ID to assign (empty = that of the memory volume)
        int scsiId = 7, initDrive = 2, initVol = 0, bootDrive = 4, fastDel = 0, overwrite = 0, cdp = 0;        // SCSI page: drive 0-7 = SCSI:n, 8 = Floppy; bootDrive 0 Default, 1 Floppy, 2-9 SCSI:0-7; initVol 0 = Off, n = Volume 64+n                                 // controller 0 Panel+LCD, 1 Mouse+CRT, 2 RC100+CRT
    } sys;
    // System Backup memory (manual Adv. p.3-85 / Load/Save System Parameters): F3 SavePRM copies System PRM / SCSI / MIDI there, F1 LoadPRM back; the host keeps it in a file
    std::string ldsvMsg; int ldsvMs = 0;
    bool isSysPrm() const { return pageId == "SysPRM" || pageId == "SysPRM2" || pageId == "SysSCSI" || pageId == "SysMIDI" || pageId == "SysVolID"; }
    int sysPageAt (int x, int y) const;                // "Page< n>" box of the System Parameter pages
    void drawSysPrm (Screen& s) const;
    void drawSysDump (Screen& s) const;
    int sysDump = 0, sysDumpMs = 0, sysDumpCnt = 0, sysDumpTot = 0;      // MIDI dump in progress: 1 Volume, 2 System, 3 Sample
    bool sysDone = false;                                                // "!!Complete" in the message line
    void sysStartDump (int kind);
    std::vector<std::vector<uint8_t>> sysQueue; size_t sysSent = 0;        // SysEx messages of the running dump (sent one by one with the counter: Volume = DT1 records, Sample = MIDI Sample Dump)
    void sysVolIdExec();
    bool sysDumpTick (int ms);
    void drawSysHead (Screen& s, const std::string& info) const;
    int lastVel = -1;                                  // velocity of the last note-on from the host (Partial SMT graph arrow)
    int qsTmp = 0;                                     // value of a Quick Sampling field that is not stored as such (coarse / fine of a partial)
    void drawPartialQS (Screen& s) const;
    double freeSec() const;
    bool qsLoop = false;                              // Sampling Loop page was opened from Performance Q-Sampling
    // Sampling Loop (F4 Loop of Performance Q-Sampling): edited point (0 Start, 1 Loop, 2 End, 3 R-Loop, 4 R-End), ST&LP, L.Lock, key-on mode, graph mode, zoom X / Y, Move.L
    // generic Exec run for the Sample pages (Now Working -> Complete) + Rate / Bit / Comp / Insert / Mixing / Combine functions
    int opSt = 0, opMs = 0, opKind = 0, inS1 = -1; void opStart (int kind); bool opFinish(); void drawOpMsg (Screen& s) const; void drawInHover (Screen& s) const;
    bool rcRun(); bool bcRun(); bool ceRun(); bool inRun(); bool opCant (const char* why);
    int inSlot1() const; int inSlot2() const; int inFieldAt (int x, int y, int& row, int& endCol) const; long inGet (int id) const; void inSet (int id, long v); void inStep (int id, int dir, long step);
    bool inGroup (int x, int y, int& id, int& row, int& col0, int& n, long& step) const;
    bool atnNumGroup (int x, int y, int& col0, int& n, long& step) const; bool atnOnMode (int x, int y) const; bool atnOnFade (int x, int y) const; bool atnOnRow (int x, int y) const; void atnStep (int dir, bool fade); int atnMode = 0, atnSt = 0, atnMs = 0; bool atnFade = true; bool tsSearch = false; long tsCur = -1; bool tsZoomOn = false; std::string tsMsg; long tsFrom = 0, tsTo = -1; int tsSel = 0; bool tsGroup (int x, int y, int& row, int& col0, int& n, long& step) const; void tsStep (int row, int dir, long step); int tsRatio = 100, tsFade = 20, tsCor = 0, tsFin = 0; int ceThr = 50, ceRatio = 100, ceLevel = 100, ceAtk = 0, ceRel = 0; bool ceNorm = false; void trRun(); long inF1 = 0, inT1 = -1, inF2 = 0, inT2 = -1; long inFd1 = 0, inFd2 = 0, inFd3 = 0, inFd4 = 0, inDelay = 0; int inLv1 = 127, inLv2 = 127, inKey = 0, inS2 = -1; void aeRun(); void csRun(); bool csSearch = false; long csFrom = 0, csTo = -1, csFade = 0; int csSel = 0, csKey = 0; bool opNorm = false; bool trSearch = false; long trFrom = 0, trTo = -1, trFF = 0, trTF = 0, trCur = -1; int trSel = 0, trZy = 5; bool trGroup (int x, int y, int& row, int& col0, int& n, long& step) const; void trStep (int row, int dir, long step); bool onTrDetail (int x, int y) const; bool bcSearch = false; long bcFrom = 0, bcTo = -1; int bcSel = 0, bcBit = 0, bcSkip = 0; int bcField (int x, int y) const; void bcStep (int id, int dir); int rcNew = -1, rcCoarse = 0, rcFine = 0; int rcField (int x, int y) const; void rcStep (int id, int dir); int ceField (int x, int y) const; int ceDrag = 0; int ceHit (int x, int y) const; void ceDragTo (int x, int y); void ceStep (int id, int dir); int dfSt = 0, dfMs = 0; bool dfOvf = false; std::vector<int16_t> dfOut; std::string dlgHead = "Can't Execute."; int dlgHeadCol = 13; void dfStart(); int dfMode = 0, dfCut = 100, dfRes = 0, dfLevel = 127; int dfField (int x, int y) const; void dfStep (int id, int dir); int tsZoomY = 0; void tsYStep (int dir); bool tsYAt (int x, int y) const; int tsMoveL = 0; bool tsLAt (int x, int y) const; int tsPointAt (int x, int y) const; void tsPointClick (int w, int dir); long tsLvPos() const { return tsMoveL && ! opNorm ? (tsTime >= 0 ? tsTime : tsCur) : -1; } int tsSt = 0, tsMs = 0; bool tsAuto = false; double tsFreed = 0; int tsField (int x, int y) const; void tsFieldStep (int id, int dir); void tsRun();                  // Time Stretch values
    bool lsGraph = false, lsWide = false;                         // lsWide: W.Graph = enlarged wave-graph view of Loop&Smoothing (capture 09.12. 17:15)
    void drawLsWide (Screen& s, const DiskVolume::Smp& sm) const;
    bool lsWideDown (int x, int y, int dir, int k);                       // clicks in the enlarged view (manual OP-760-1 p.4-5 .. 4-8)
    long lsWideStripPos (const DiskVolume::Smp& sm, int x) const;
    void qlMoveTo (long pos);
    std::bitset<512> atnMarks; bool atnAll = false; int atnTop = 0;                      // Auto Trun/Norm: marked samples of the visible 16 (check mark; photo 5e0dfbce had 4 and 7)   /* Loop&Smoothing (Sample menu): the detail graph is only drawn after W.Graph (photo 08.12.: right after selecting the sample the zoom is empty and X/Y/L show ---) */
    long qlDa = 0, qlDb = 0;
    int plMode = 0, plDir = 1, plPct = 0, plZone = -1; double plPos = 0; long plA = 0, plB = 0;     // play display (simulation only): 1 = red bar (play from the Start value), 2 = green bar (play from the marked area)
    uint32_t plId = 0; bool plWrap = false; int plB0y = 0; void plSend (bool on); bool scrollAt (int x, int y, int& side) const; void scrollDown (int side, int dir); void plStart (int zone, int x, int y); void plUpdate (int x, int y); void plStop(); int plEnd() const; bool plBar (int& x0, int& x1, int& col) const; long qlWinStart = 0; bool qlZoomed = false; bool qlFit() const { return qlHas && ! qlZoomed; }      // zoom changed after marking: the area stays marked and the window keeps its start, only the magnification changes
    int qlSel = 0, qlKeyOn = 0, qlGraph = 0, qlZx = 0, qlZy = 5, qlMoveL = 0; bool qlStLp = false, qlLock = false, qlNorm = false, qlStereo = false;       // qlNorm: [Fast] / [Norml] field (captures 09.12.)
    int qlField (int x, int y) const;                 // field under the pointer: 0-4 points, 10-14 mode / fine / tune, 20-23 graph / zoom X / Y / Move.L, 30 Start label, 40-44 star (auto search), 50-54 label (select), -1
    bool qlEdit (int id, int dir, long step = 1);     // step: size of the touched digit group (1, 100, 10000 ...)
    bool qlGroup (int id, int x, int& col0, int& n, long& step) const;   // long numbers: the pair of digits under the pointer (from the right: 2 digits, 2 digits, rest); false = whole field
    bool qlOver (int x, int y) const;                 // overview or wave strip
    int  qlZone (int x, int y) const;
    int  qlZoneW (int x, int y) const;                                   // enlarged view: box zones (0 overview, 1 box under it, 2 strip, 3 left box strip, 4 bar above detail, 5 detail, 6/7 scroll switches, 8 left box detail, 9 play bar)
    int  lsWField (int x, int y) const;                                  // enlarged view: fields (20-25 bottom row, 100 value of the selected point, 101-106 labels St SL Ls Ed Rs Re)
    int  stereoPartner (int q) const;                                    // index of the -L / -R partner sample (-1 = none)
    void lsStereoToggle();
    long qlFrom (const DiskVolume::Smp& sm) const;     // first sample shown by the detail graph (Point mode)
    void qlHoverTime();                                // red marker = position under the mouse in the detail graph (stays after leaving)
    long qlTime = -1; bool qlQuiet = false;
    bool qlHas = false, qlDrag = false; long qlAa = 0, qlAb = 0, qlAnc = 0;   // area marked in the strip with the right mouse button (shown in the detail graph)
    long qlWinOf (long words) const;
    long qlPosAt (int x, long words) const { return std::min (std::max (0L, words - 1), (long) ((double) std::max (0, std::min (461, x - 32)) * std::max (29.2, (double) std::max (1L, words) / 461.0))); }                 // hover zones of the graphs (measured on photos), -1 = none
    void qlSetPoint (int x);
    void qlTruncate();
    long qlVal (const DiskVolume::Smp& sm, int i) const { return i == 0 ? sm.startW : i == 1 ? sm.susS : i == 2 ? sm.susE : i == 3 ? sm.relS : (sm.relE < 0 ? sm.words - 1 : sm.relE); }
    bool fromSampling = false;                        // Loop&Smoothing opened after sampling: title "Sampling Loop"
    int bootStage = 0;                                // 0 off, 1 System Initialize (logo), 2 splash (System Loading), 3 Wave Memory text page          // Loop&Smoothing / Sampling: values, graph frames (measured on a video of a real S-760)
    // Disk Load
    int tgSel = 0;                                   // Disk Load target (Select Target): 0 Volume ... 7 Perform PRM (manual Advanced p.3-70, item 59)
    std::string idSel;                               // Disk Load volume-ID filter (Select Volume ID); empty = All
    int diskCd = -1;                                 // current drive (index into the drive list, -1 = no drive)
    struct MarkSet                                           // marks of the Disk Load list: any number of files (a target list can hold thousands of samples; item 59)
    {
        std::vector<uint8_t> b;
        bool get (int i) const { return i >= 0 && i < (int) b.size() && b[(size_t) i]; }
        void flip (int i) { if (i < 0) return; if (i >= (int) b.size()) b.resize ((size_t) i + 1, 0); b[(size_t) i] ^= 1; }
        void setAll (int n) { b.assign ((size_t) std::max (0, n), 1); }
        bool all (int n) const { for (int i = 0; i < n; ++i) if (! get (i)) return false; return n > 0; }
        unsigned operator>> (int i) const { return get (i) ? 1u : 0u; }                     // (diskMarks >> i) & 1 as before
        MarkSet& operator= (unsigned long long m) { b.clear(); for (int i = 0; i < 64; ++i) if ((m >> i) & 1ull) flip (i); return *this; }
        bool operator== (unsigned long long m) const { for (int i = 0; i < (int) b.size(); ++i) if (b[(size_t) i] && (i >= 64 || ! ((m >> i) & 1ull))) return false; for (int i = 0; i < 64; ++i) if (((m >> i) & 1ull) && ! get (i)) return false; return true; }
        bool operator!= (unsigned long long m) const { return ! (*this == m); }
    };
    mutable MarkSet diskMarks;                             // marked files of the list (bit per file; up to 128 volumes of a hard disk / CD)
    mutable int diskTop = 0;                                 // first file shown (lists longer than 16 rows scroll with the wheel)
    int diskRowAt (int x, int y) const;              // file row 0-15 under the pointer, -1 none
    bool onSampSym (int x, int y) const { return (pageId == "Sampling" || pageId == "Truncate" || (pageId == "LoopSmooth" && ! qsLoop) || (isSampleOpPage() && pageId != "AutoTrunNorm")) && sampSt == SampSt::Idle && overlay == Overlay::None && ! ascii && ! selSample && ! svDialog() && x >= 0 && x < kCellW && y >= 4 * kCellH && y < 5 * kCellH; }   // the cyan sample symbol: opens the sample list
    // pages with the sample line "[ n]name" in row 4 (09.12.: all of them behave alike - hover bar, Dec/Inc, held button repeats); not in the Search / Q-Sampling states, whose header is drawn separately
    bool sampLinePage() const { return pageId == "Sampling" || pageId == "Truncate" || pageId == "AreaErase" || pageId == "CutSplice" || pageId == "BitConvert" || pageId == "TimeStretch" || pageId == "RateConvert" || pageId == "CompExpand" || pageId == "DigitalFilter" || (pageId == "LoopSmooth" && ! qsLoop); }
    bool onOrigKey (int x, int y) const { return pageId != "Sampling" && ! lsWide && onSampName (kCellW, 4 * kCellH) && x >= 26 * kCellW && x < 39 * kCellW && y >= 4 * kCellH && y < 5 * kCellH && loopSample() >= 0; }       // "Orig Key: A#3" (capture 09.12. 15.51: bar over columns 26-38); same pages as the sample line
    void stepOrigKey (int dir);                         // Dec / Inc of the original key (A0..C8 = 21..108, manual Advanced p.3-42)
    bool onSampName (int x, int y) const { return sampLinePage() && ! (tsSearch && ! tsLike()) && ! trSearch && ! csSearch && ! bcSearch && sampSt == SampSt::Idle && overlay == Overlay::None && ! ascii && ! selSample && ! svDialog() && x >= kCellW && x < 22 * kCellW && y >= 4 * kCellH && y < 5 * kCellH; }   // name line: left / right button steps through the samples
    void openNameEdit() { ascii = true; asciiBuf = sampName; asciiOw = true; asciiCur = std::min (15, (int) asciiBuf.size()); }      // ASCII keyboard on the sample name
    bool slotFilled (int i) const { if (! partOk() || i < 0 || i >= (int) mem().samples.size()) return false; const auto& s = mem().samples[(size_t) i]; return s.words != 0 || ! s.pcm.empty(); }      // a stored sample sits on this position (not an empty one)
    int freeSlotIdx() const { if (! partOk()) return 0; const int n = (int) mem().samples.size(); for (int i = 0; i < n; ++i) if (! slotFilled (i)) return i; return std::min (511, n); }   // first empty position
    int smpTarget = -1;                                              // sample slot shown in the name line (-1 = the next free slot)
    void stepSmpTarget (int dir, long step = 1);
    bool smpNumGroup (int x, int y, int& col0, int& n, long& step) const;   // sample number: pair of digits under the pointer
    void smpNumHover (Screen& s, const std::string& num) const;
    bool onDiskCd (int x, int y) const;              // pointer on the CD[...] drive name
    void markAll (bool on);
    int infoFile = -1, infoTop = 0;                  // Disk File Info window: file row, first visible line
    bool onInfoArrows (int x, int y) const;
    // Partial TVF / TVA (measured on photos of a real S-760)
    int splMidi = 0, splMode = 1;                    // Patch Split: F1 MIDISel / MIDISet / MIDIOff, F2 1Key / O.W / Move
    mutable int splFor = -1, splPart = 0, splLo = 21, splHi = 108, splType = 0;     // pending values of the split area of the note (splPart 0 = Off, n = partial n)
    bool splHeld[128] = {};                          // notes started by MIDISet (their note-off is passed on to the screen keyboard path)
    void splitSync() const;
    int splitPartOf (int note) const;
    void splitSet (int lo, int hi);
    // Performance Quick Sampling (F1 Q-Samp on Perform Play 1)
    bool isQs() const { return pageId == "PerfQS" || pageId == "PatchQS"; }          // Quick Sampling pages of the Perform (part) and the Patch (selected patch)
    std::string qsFrom = "PerfQS";                   // page the Quick Sampling loop screen returns to
    mutable int qsPart = 0, qsNote = 60, qsLo = 21, qsHi = 108, qsType = 0, qsPendKey = -1;   // L.P / U.P / Type: edited values until F2 MoveSet (qsPendKey = patch * 1000 + note they belong to)
    void qsSync() const;                               // L.P / U.P / Type follow the partial under the note when note or patch change
    int qsFieldAt (int x, int y) const;                // note row: 0 L.P, 1 U.P, 2 Type, -1 none
    void qsMoveSet();                                  // F2 MoveSet (manual Adv. 3-10): the partial under the note is split to L.P..U.P with the Assign Type   // part 1..32 (0-based), note number, lower / upper key point, assign type (0 Poly, 1 Mono, 2.. Exc1..)
    bool qsMidi = true;                               // F3 MIDISel: notes of an external keyboard choose the note number
    void drawPerfQS (Screen& s) const;
    void drawQsLoop (Screen& s) const;                // Sampling Loop page opened from Performance Q-Sampling (F4 Loop)
    int loopSample() const;                           // (Insert / Mixing / Combine W.Graph: the target source)                           // sample shown on the Loop pages: Q-Sampling note (qsLoop) or the slot chosen in the Sample menu (-1: none)
    void lsExec(); void lsRecover();                  // Loop & Smoothing: F5 Exec = smoothing (crossfade), F4 Recover = restore the wave from before
    std::vector<int16_t> lsBak; int lsBakIdx = -1;
    DiskVolume::Smp recBak; int recIdx = -1; double recFreed = 0;            // Recover (manual 2552 / System "Recover Function"): the sample before the last Exec
    void recSave (int q); void recRestore(); bool recPage() const;
    int qsSample() const;                             // sample under the note of the Q-Sampling page (-1: none)
    bool qsData (int& pi, int& pt, int& lo, int& hi) const;   // patch of the part, partial under the note, key range of that partial (false: no data)
    int curNote = 60;                                // selected note on Patch Split
    int curPatch = 0;                                // patch shown on Patch Common (0-based)
    int curPartial = 0;                              // partial shown on the Partial pages (0-based)
    bool isEnvPage() const { return pageId == "PartialTVF" || pageId == "PartialTVA"; }
    bool partGlobal = false;
    bool smtStereo = false;
    // Volume Dump FD (OP-760-1 p.~1060): 8 dump places of a 2HD floppy; Save = parameters of the memory volume, Load = back into memory (the samples come with it here)
    std::vector<DiskVolume> vdSlot = std::vector<DiskVolume> (8); uint8_t vdUsed = 0, vdMark = 0; int vdCur = 0; std::string vdMsg; int vdMs = 0;
    int vdRowAt (int x, int y) const;
    void drawVolDump (Screen& s) const;
    const MenuDef& menuOf (int t) const;               // the menus; t = 6: the Command menu of the current mode (manual Adv. chapter 5)
    // Command dialogs (manual Adv. 5-8 / 5-9): 1 Rename Partials, 2 Template, 3 Set Stereo/Mono
    int cmdKind = 0, cmdAsk = 0, cmdSrc1 = 0, cmdSrc2 = 1, cmdSel = -1, cmdMs = 0; bool cmdUser = false; std::string cmdMsg;
    // Template (manual Adv. 7-21, all rows of the table): tvf = mode cut res cutKF kfPt curve curveSens depth envVel envPitch timeVel timeKF rVelo T1 L1 T2 L2 T3 L3 T4 L4 (21)
    //                                                     tva = curve curveSens levelKF kfPt timeVel timeKF rVelo T1 L1 T2 L2 T3 L3 T4 L4 (15)
    struct Tpl { std::string name; int tvf[21]; int tva[15]; bool used = false; };
    static Tpl tplOf (const DiskVolume::Partial& pa);
    static void tplPut (const Tpl& t, DiskVolume::Partial& pa);
    Tpl tplUser[10];
    static const Tpl* tplPreset();
    void drawCmd (Screen& s) const;
    void drawCmdWide (Screen& s) const;
    void drawRenameAsk (Screen& s) const;
    bool cmdClick (int x, int y, int dir);
    void cmdApply();
    void atnRun();                                     // Auto Trun/Norm Exec on the marked samples
    int pkIdx = 0;
    int rcDetNote = -1, rcDetCent = 0, rcDetSmp = -1;   // Rate Convert F1 Correct: detected pitch of the sample (key number + cents), -1 = not detected yet ("[***]")
    void rcCorrect();                                     // F2 Key On Mode of the sample edit pages (index into keyOnList); valid only while the page is open (manual)
    const std::vector<std::string>& keyOnList() const; // the modes of this page (manual Adv. 3-5x), empty = page has none
    void keyOnApply();                                 // the engine starts notes as the mode says (Loop page codes 0-4, 5 From..To, 6 To..end)
    bool partFromPatch = false;                        // the Partial pages were opened from a Perform / Patch page (Global edit allowed)                            // Partial SMT F2 Mono / Stereo (OP-760-1): Stereo edits components 1+2 / 3+4 together
    bool smtStereoAt (int x, int y, int& comp) const;  // pointer on "*[1]" / "*[3]": comp 0 / 2
    bool smtStereoStep (int comp, int dir);            // assigns the previous / next stereo pair (-L / -R) to the two components
    bool smtIsPair (int i) const;                      // samples i (-L) and i+1 (-R) form a stereo pair (user 15.12.: name ends -L / -R)                           // Partial pages F1 Edit Mode: false Single, true Global
    bool isPartPage() const { return isEnvPage() || pageId == "PartialCommon" || pageId == "PartialLFO" || pageId == "PartialSMT"; }
    void drawPartHead (Screen& s, const DiskVolume::Partial* pa, int pi) const;
    void drawPartCommon (Screen& s) const;
    void drawPartLfo (Screen& s) const;
    void drawPartSmt (Screen& s) const;
    bool onPartialName (int x, int y) const { return (isPartPage() || isPatchPage() || pageId == "PartialQS") && overlay == Overlay::None && y >= 4 * kCellH && y < 5 * kCellH && x >= kCellW && x < 22 * kCellW; }   // from column 1: column 0 is the List/Name switch (photo Patch Common: the bar starts at column 1)
    bool onEnvGraph (int x, int y) const { return isEnvPage() && overlay == Overlay::None && x >= 208 && x < 624 && y >= 152 && y < 192; }
    void drawEnvPage (Screen& s) const;
    void drawPatchCommon (Screen& s) const;
    void drawPatchHead (Screen& s) const;
    void drawSplitBar (Screen& s) const;
    bool isPatchPage() const { return pageId == "PatchCommon" || pageId == "PatchControl" || pageId == "PatchSplit"; }
    bool patchHave() const { return partOk() && ! mem().patchInfo.empty(); }      // the memory, not the floppy (14.12.: converted Akai patches without a floppy)
    // Disk Save (measured on screenshots of a real S-760): confirmation -> caution (system disk) -> format question -> formatting -> working (log) -> change disk
    enum class SvSt { Idle, Confirm, Caution, DataDisk, NotFmt, Formatting, Working, ChangeDisk, NameAsk, Scan, CantExec, PleaseDisk1, SameName };
    struct SvEv { int kind; std::string text; int blocks; };       // kind 0 heading, 1 name
    SvSt svSt = SvSt::Idle;
    int svDisk = 0, svDisks = 1, svFmt = 0, svCount = 0, svMs = 0, svNext = 0, svTotal = 0;
    bool svFormatted = true, svAsked = false;
    // Disk Save onto a hard disk image (18.12.): target, Volume ID (empty = Thr), marks of the memory list, a run in progress
    int svTg = 0, svTop = 0; std::string svId; std::vector<char> svHdMark; bool svHd = false; std::string svHdName; RolandHd::SaveResult svHdCnt;
    bool hdSaveMode() const;                          // Disk Save with a Roland hard disk image as current drive
    std::vector<std::pair<std::string, double>> svHdList() const;   // the memory list of the target (name, seconds)
    RolandHd::SaveReq svHdReq() const;
    bool svHdRun (int sameName);                       // writes; false: error dialog
    int svSnButton (int x, int y) const;               // "Same Name Found": 1 Yes, 2 No, 3 Cancel
    std::vector<SvEv> svScript;
    std::vector<std::pair<int, std::string>> svLog;
    unsigned saveMarks = 0;                                          // marked volumes of the Save list
    std::map<int, std::pair<std::string, std::vector<uint8_t>>> diskImgs;   // disk number of the set -> (file name, bytes) of the loaded images
    // Disk Load (measured on 13 screenshots): Load -> Confirmation (Yes = clear memory first / No / Cancel) -> File Scanning -> Please, Disk No. n -> Now Working (log, counter, Int. falls)
    enum class LdSt { Idle, Confirm, SameName, Scan, Please, Working };
    struct LdEv { int disk; std::string text; int blocks; double sec; int vi = -1, si = -1; };       // text empty = ask for the disk
    LdSt ldSt = LdSt::Idle;
    int akSt = 0;                                    // Convert LD[A] like Load: 1 Confirmation (Clear Internal Memory?), 2 File Scanning, 3 Now Working (log)
    DiskVolume akPend; bool akClear = false; std::vector<LdEv> akScript; size_t akNext = 0; int akMs = 0;
    bool akLdClick (int x, int y, int dir); bool akTick (int ms); void akStart (bool clear);
    std::vector<LdEv> ldScript;
    std::vector<std::string> ldLog;
    std::vector<int> ldVols;                                         // volumes (file numbers) that are loaded
    int ldTg = 0; std::vector<int> ldItems;                          // Target of the running load and the marked items (item numbers of the disk, item 59)
    std::vector<int> markedSrc() const;                              // the marked entries of the Disk Load list as numbers of the disk (volume / item)
    int perDisk() const { return floppy.volumes.empty() ? 146 : std::max (1, floppy.volumes[0].perDisk); }       // wave blocks per disk of the loaded set (66 on 720 KB disks; item 69)
    int smpDisk (const DiskVolume::Smp& sm) const { return sm.raw.size() >= 0x30 ? sm.raw[0x29] : sm.startBlock / perDisk(); }    // disk of the set that holds the first block (record +0x29; item 59)
    int ldNext = 0, ldMs = 0, ldCount = 0, ldDiskNo = 0, ldFile = 0;
    std::string ldVol;
    bool ldAsked = false;                                            // the Finder dialog for the missing disk was opened
    DiskVolume memVol;                                               // the internal memory (sounds loaded with Load; Yes clears, No appends)
    bool memLoaded = false;
    bool partOk() const { return memLoaded || (floppy.ok && ! floppy.volumes.empty()); }      // internal memory present (user 14.12. 11:22: the Partial pages read the floppy instead of the memory)
    bool partHave() const { return partOk() && ! mem().partials.empty(); }
    const DiskVolume& mem() const { static const DiskVolume none; return memLoaded ? memVol : floppy.volumes.empty() ? none : floppy.volumes[0]; }      // no disk and nothing loaded: an empty volume (before: read past an empty vector, e.g. System MIDI right after the start)
    DiskVolume& mem() { if (! memLoaded && floppy.volumes.empty()) floppy.volumes.resize (1); return memLoaded ? memVol : floppy.volumes[0]; }
    bool inSend = false;
    void emitMidi (const uint8_t* m, int n);
    int curPerf = 0;                                                 // performance shown on Perform Play (numbers run on over all loaded volumes)
    bool onPerfNumber (int x, int y) const { return pageId == "PerfPlay1" && overlay == Overlay::None && ! selSample && ! ascii && playCount() > 0 && y >= 4 * kCellH && y < 5 * kCellH && x >= 1 * kCellW && x < 21 * kCellW; }       // number + name (photo 09.12.: hover bar over "[ n]name", Dec/Inc)
    bool onPerfSym (int x, int y) const { return pageId == "PerfPlay1" && overlay == Overlay::None && ! selSample && ! ascii && ! selPatch && playCount() > 0 && x >= 0 && x < kCellW && y >= 4 * kCellH && y < 5 * kCellH; }       // document symbol of the performance (hover: framed, status List/Name)
    void selectPerf (int i);
    bool ldClear = true, ldFull = false;
    int ldPolicy = 0;                                 // identical names while loading without clearing: 0 add, 1 overwrite, 2 skip (Same Name! Overwrite? / Overwrite Switch)
    std::set<std::pair<int, int>> ldSkipped;                         // samples (volume, index) that did not fit into the wave memory                                          // the floppy's sounds are in the internal memory (after Load)
    double ldIntSec = 363.8;                                         // free internal memory
    bool ldDialog() const { return ldSt == LdSt::Confirm || ldSt == LdSt::SameName || akSt == 1 || wvAsk; }
    bool svDialog() const { return ldDialog() || svSt == SvSt::SameName || svSt == SvSt::Confirm || svSt == SvSt::Caution || svSt == SvSt::DataDisk || svSt == SvSt::NotFmt || svSt == SvSt::ChangeDisk || svSt == SvSt::NameAsk || svSt == SvSt::CantExec; }
    bool svBusy() const { return svSt != SvSt::Idle || ldSt != LdSt::Idle || akSt != 0; }
    int ldButton (int x, int y) const;                               // 1 Yes, 2 No, 3 Cancel, 0 none
    bool ldClick (int x, int y, int dir);
    int ldSameNames() const;
    void ldStart (bool clear);
    bool ldTick (int ms);
    void drawLoadDialog (Screen& s) const;
    void svRects (int r[2][4]) const;                                // Yes / No button rectangles of the open dialog
    int svButton (int x, int y) const;                               // 1 Yes, 2 No, 0 none
    bool svClick (int x, int y, int dir);
    void svStartPass();
    void svSaveImage (int disk);
    void svBuildScript (int disk);
    void drawDiskSave (Screen& s) const;
    void drawSaveDialog (Screen& s) const;
    void stepPartial (int d);
    int envFieldAt (int x, int y) const;               // editable value under the pointer on TVF / TVA (-1 none)
    int sliderDrag = -1;                               // field id of the slider dragged with the mouse
    int sliderAt (int x, int y) const;                 // field id of the slider under the pointer (-1 none)
    int* envRef (int id, int& lo, int& hi);
    bool setEnv (int id, int value);
    int envDrag = -1;                                  // envelope point dragged with the mouse (0-2 = points 1-3, 3 = end point), -1 none
    bool envPoints (int px[4], int py[4]) const;       // pixel positions of the draggable points of the current envelope
    int envHit (int x, int y) const;
    bool envDragTo (int x, int y);
    bool editEnv (int id, int dir);                    // dir -1 Dec / +1 Inc; the new value goes to the engine
};
}
