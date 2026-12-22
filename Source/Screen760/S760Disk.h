#pragma once
// S-760 / S-770 sound disk image (1.44 MB floppy, raw sectors, as .IMG / .OUT).  No JUCE dependency.
// Layout as far as it is known (measured on Docs/Testdisketten/L701_1.OUT, a Roland "SYS-772 Sound Disk"):
//   0x0004  "S770 MR25A", 0x0020 disk label, 0x0100 counts (u16 little endian at 0x108: performances, patches, partials, samples)
//   0x0180  volume names (16 bytes "ID :Name"), 0x4e00 performances (0x100 each), 0x8e00 patches (0x100), 0x10e00 partials (0x80),
//   0x18e00 samples (0x30 each, ten per 0x200 sector).  Sample data are not on the disk (they stay in the sample library).
#include <array>
#include <utility>
#include <cstdint>
#include <string>
#include <vector>

namespace s760
{
struct DiskVolume
{
    DiskVolume() { for (int i = 0; i < 16; ++i) { partPatch[i] = -1; partChan[i] = i + 1; partLevel[i] = 127; } }
    std::string id, name;                              // "MLT", "Rock MLT Set"
    int nPerf = 0, nPatch = 0, nPartial = 0, nSample = 0;
    int partPatch[16], partChan[16];                   // first performance: patch index (-1 = Off) and MIDI channel (1-16) of each part
    int partLevel[16];                                 // part level 0-127 (perf byte +0x40, bit 7 = MIDI ch on)
    std::vector<int> patchPc;                          // program change number of each patch (patch record +0x10)
    double usedSec = 0;                                // all samples of the volume: words / 44100 (matches "Used" on the real S-760)
    struct Smp
    {
        std::string name; double sec = 0; int key = 60;          // name, length (words / rate), original key
        int fcode = 0, loopMode = 0, blocks = 0;                  // frequency code (+0x2c), loop mode (+0x24), 512-byte blocks of wave data (+0x2a)
        long words = 0, loopStartW = 0, loopEndW = 0;             // word addresses of the record (end of sustain loop = loopEndW)
        std::vector<int16_t> pcm;                                 // the whole sample (16 bit, 12 bit left aligned); blocks that are on another disk of the set are silent
        int startBlock = 0, haveBlocks = 0;                       // first block in the wave memory, blocks of this sample that are present
        bool complete = false;                                    // all blocks present
        long startW = 0, relE = -1;                               // start point (record +0x10), release loop end (+0x20; -1 = last word)
        int loopSm = 1, relSm = 1;                                // Loop / Release Loop smoothing length in words (Loop & Smoothing page; not on the disk image yet, range guessed)
        int lpFine = 0, lpTune = 0, rlFine = 0, rlTune = 0;       // loop / release loop fine start (0-255) and tuning (-50..50 cents): edited on the Loop page (not on the disk image yet)
        long susS = 0, susE = 0, relS = 0;                        // sustain loop start / end, release loop start (word addresses; the sample ends at words)
        bool truncated = false; double period = 0;                // (unused, kept for older code)
        std::vector<uint8_t> raw;                                 // the 0x30 byte record as it was loaded (empty = new): fields we do not know are written back unchanged (Disk Save to HD, 18.12.)
    };
    std::vector<Smp> samples;                          // sample records
    struct Partial
    {
        int smp[4] = { -1, -1, -1, -1 }; int velLo[4] = { 1, 1, 1, 1 }, velHi[4] = { 127, 127, 127, 127 };
        int slotLevel[4] = { 127, 127, 127, 127 }, slotPan[4] = { 0, 0, 0, 0 }, tune[4] = { 0, 0, 0, 0 };       // SMT slot: level 0-127, pan -32..32, coarse * 100 + fine in cents
        int level = 127;                                                       // partial level
        int kf[4] = { 8, 8, 8, 8 }, fadeL[4] = { 0, 0, 0, 0 }, fadeH[4] = { 0, 0, 0, 0 };   // SMT slot: pitch key follow in 1/8 (8 = Norm, 0 = Off), fade widths low / high (record +2, +8, +10: guessed from the test disks)
        int pan = 0, outA = 0, coarse = 0, fine = 0, smtVel = 1;               // Partial Common (not on the disk image yet): panning -32..32, output A-D / 1-8, tune, SMT velocity control
        int lfoDetune = 0, lfoKF = 0, lfoPan = 0;                              // Partial LFO: rate detune, delay key follow, PAN depth (not on the disk image yet)
        std::string name;                                                      // 16 characters ("MLT:Rc Tn SAXD#3")
        // values shown on the TVF / TVA pages (bytes partly guessed, see HD_Notizen.md): velocity curve 1-4, curve sens, time vel sens, key follow, R.velo sens, KF point (note)
        int tvfCurve = 1, tvfCurveSens = 0, tvfTimeVel = 0, tvfCutKF = 0, tvfKfPt = 60, tvfPitch = 0, tvfKeyF = 0, tvfRVel = 0;
        int tvaCurve = 1, tvaCurveSens = 0, tvaTimeVel = 0, tvaLevelKF = 0, tvaKfPt = 60, tvaKeyF = 0, tvaRVel = 0;
        int tvfMode = -1, tvfCut = 127, tvfRes = 0, tvfVel = 0, tvfDepth = 0;   // TVF: mode -1 off / 0 LPF / 1 BPF / 2 HPF, cutoff, resonance, cutoff velocity sensitivity, envelope depth (-63..63)
        int tvfL[4] = { 0, 127, 127, 127 }, tvfT[4] = { 0, 0, 0, 0 };          // TVF envelope (same scheme as TVA)
        int lfoWave = 0, lfoRate = 64, lfoSync = 1, lfoDelay = 0, lfoPitch = 0, lfoTvf = 0, lfoTva = 0;   // LFO: wave 0 sin 1 tri 2 saw+ 3 saw- 4 square 5 rnd 6 bend+ 7 bend-, depths -63..63
        int tvaL[4] = { 0, 127, 127, 127 }, tvaT[4] = { 0, 0, 0, 0 };          // TVA envelope: levels 0 (= start and end), 1, 2, 3 (sustain); times 1, 2, 3, 4 (release), 0-127
        std::vector<uint8_t> raw;                                              // the 0x80 byte record as loaded (empty = new)
    };
    std::vector<Partial> partials;                     // partial records: four sample slots (velocity layers)
    struct PatchInfo { int level = 127, pan = 0, octave = 0, tune = 0, cutoff = 0, coarse = 0, fine = 0, outA = 12, prio = 0, analog = 0, oneShot = 0, reso = 0, attack = 0, release = 0, vsens = 0, smtSel = 0, smtSens = 0, ctrlSel = 2, bendUp = 2, bendDown = 2, ctl[8][4] = {}; uint8_t type[88] = {}; std::vector<uint8_t> raw; };   // raw: the 0x100 byte floppy-form record as loaded (empty = new)
    // type per key: 0 Poly, 1 Mono, 2.. Excl 1.. (guessed)
    static const int kCtlOff[8][4];                      // patch record byte of the controller matrix (rows pitch, TVF, TVA, LFO rate, LFO pitch / TVF / TVA / PAN; columns Bend, A.T, Mod, Ctrl; 0 = none)       // patch: level, total pan -31..32, octave shift, coarse * 100 + fine cents
    std::vector<PatchInfo> patchInfo;
    std::vector<std::array<int16_t, 88>> patchKey;     // patch records: partial number for each key 21-108 (-1 = none)
    struct PerfMap { int patch[16], chan[16], level[16]; std::vector<uint8_t> raw; };    // raw: the 0x100 byte floppy-form record as loaded (empty = new)
    std::vector<PerfMap> perfMaps;                     // parts of every performance (patch index -1 = off), same order as perfNames
    std::vector<int16_t> mem;                          // the wave memory (4608 words per block) of the blocks that were loaded
    std::vector<uint8_t> have;                         // per block: loaded
    int diskNo = 0; bool multiDisk = false;            // number of this disk in its set (byte 0x100), set of several disks
    int perDisk = 146, setDisks = 1;                   // wave blocks per disk of the set: 146 (1.44 MB) or 66 (720 KB, D-50 bank 1of4, item 69); disks of the set (byte 0x101 + 1)
    bool noVol = false;                                // floppy without a volume (only patches / partials / samples, e.g. L706_1/2): not listed with TG Volm (item 59)
    bool hasMap = false;
    int keyOnMode = 0;                                 // Loop page preview (F2): 0 KeyStr, 1 KeyLp, 2 KeyEnd, 3 KeyR-L, 4 KeyR-E = where played notes begin; 5 KeyF-T (From..To), 6 KeyTo (To..end) of the sample edit pages
    long keyFrom = 0, keyTo = -1;                      // From / To word positions for key on modes 5 / 6 (not saved)
    std::vector<std::string> perfNames, patchNames;    // "MLT:Rock MLT Set" ...
};

struct Floppy
{
    bool ok = false;
    std::string fileName, label, error;
    std::vector<DiskVolume> volumes;
    std::vector<uint8_t> bytes;                        // the whole image, unchanged
};

constexpr long kBlockWords = 4608;
bool mergeDisk (DiskVolume& v, const std::vector<uint8_t>& bytes);      // adds the blocks of the next disk of the same set (true = taken)
void appendVolume (DiskVolume& d, const DiskVolume& s, int policy = 0);   // Load without clearing: add the sounds of s to the internal memory d (policy: 0 add all, 1 overwrite same names, 2 skip same names)
int sameNameCount (const DiskVolume& d, const DiskVolume& s);              // sounds of s whose name already exists in d
// Disk Load with a Target (manual Advanced p.3-70, item 59): tg 0 Volm 1 Pfom 2 Pach 3 Prtl 4 Samp 5 PrPM 6 PaPM 7 PfPM.
// Pfom / Pach / Prtl load the lower levels too; PrPM / PaPM / PfPM only the item itself (its links to lower levels are -1).
DiskVolume pickItems (const DiskVolume& all, int tg, const std::vector<int>& items);       // the marked items of `all` with their lower levels, renumbered, waves copied
std::vector<std::pair<std::string, double>> itemList (const DiskVolume& all, int tg);    // names and seconds (unique samples; 0 for the PRM targets) of all items of the target
void applyParams (DiskVolume& d, const DiskVolume& s, int tg);                           // PrPM / PaPM / PfPM: the parameters of s replace those of the same name in d (links of d kept); new names are added without links (GUESS)
// (patchCommon also writes the split: partial and assign type of the 88 keys)
void patchCommon (const DiskVolume& v, std::vector<uint8_t>& d, size_t count);   // writes the edited Patch Common values of the first count patches back into a disk image
void patchPartials (const DiskVolume& v, std::vector<uint8_t>& d);   // writes the edited TVF / TVA values back into a disk image (only fields that differ)
bool parseFloppy (const std::string& fileName, std::vector<uint8_t> bytes, Floppy& out);
// Disk Save (18.12.): the records of the volume in floppy form (0x1f800 bytes: counts at 0x108, performances 0x4e00, patches 0x8e00, partials 0x10e00, samples 0x18e00).
// Loaded records are taken as they were (raw) and only the edited values are written into them; new ones start from an empty record (GUESS for the unknown bytes).
std::vector<uint8_t> buildRecords (const DiskVolume& v);
std::vector<int16_t> sampleBlocks (const DiskVolume& v, int s);       // the wave data of sample s as whole blocks of 4608 words (pcm; the tail of the last block as loaded, else 0)
std::vector<uint8_t> saveMemory (const DiskVolume& v);                 // non-volatile internal memory: the whole volume as one binary image ("S7M1")
bool loadMemory (const std::vector<uint8_t>& bytes, DiskVolume& out); 
uint64_t memoryHash (const DiskVolume& v);                            // changes with every edit of the volume (host: save only when changed)  // false: not a memory image / damaged (out unchanged)   // false: out.error says why
}
