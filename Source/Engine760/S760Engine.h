#pragma once
// S-760 sound engine (no JUCE).  Plays the patches of a loaded S-760 / S-770 sound disk: MIDI channel -> part -> patch -> key -> partial -> sample (velocity layers).
// Each part has its own output: A-D = the stereo mix, 1-8 = the eight individual outputs.  A voice goes ONLY to its individual output when the host has switched
// that output on (like the real unit: a jack that is used no longer feeds the mix); otherwise it falls back to the mix.
// All parameters of the MIDI Implementation tables 2-5 are used (15.12.); the amounts of velocity curves, key follow, controller matrix, analog feel and
// the EQ of the main mix are GUESSED (manual: pictures only), see HD_Notizen.md.
#include "../Screen760/S760Disk.h"
#include <array>
#include <atomic>
#include <vector>
#include <memory>

namespace s760
{
struct PartCfg { int patch = -1, ch = 1, lev = 127, pan = 0, out = 0; bool mute = false; int lo = 21, hi = 108, lw = 0, uw = 0;
                 int partial = -1, sample = -1; bool omni = false; };      // monitor (user rule 16.12.): partial / sample played directly on all keys, omni = all MIDI channels   // patch index (-1 = Off), MIDI channel 1-16, level 0-127, pan -32..32, out 0-3 = A-D, 4-11 = 1-8 (-1 = Patch);
                                                                                                           // key range L.P / U.P with fade widths L.W / U.W (Perform Play page 6, manual Adv. p.3-3)
// settings of the whole unit: System Parameter (master tune / level), Perform EQ (8 equalizers, one per output jack) and MIDI Filter (per MIDI channel)
struct Globals
{
    int tune = 0, level = 127;                         // Master Tune -50..50 cents, Master Level 0-127
    bool eqOn = true;                                  // F2 EQ On / Bypass of the Perform EQ page
    float eqHf[8] = { 6000, 6000, 6000, 6000, 6000, 6000, 6000, 6000 }, eqHg[8] = {}, eqLf[8] = { 120, 120, 120, 120, 120, 120, 120, 120 }, eqLg[8] = {};   // Hz / dB
    int mf[9][16];                                     // MIDI Filter rows Prog, Bend, Mod, Hold, A.T (0 -, 1 C, 2 P), Vol, Pan, P.L, Vel (curve type 1-7, 0 = -) per channel; 0 = blocked
    Globals() { for (int r = 0; r < 9; ++r) for (int c = 0; c < 16; ++c) mf[r][c] = r == 7 || r == 8 ? 0 : 1; }
};

// Listening (Loop & Smoothing play boxes): the Ui hands over one command; the audio thread plays pcm[a..b] with direction and speed (percent) while 'on'.
struct PreviewCmd { uint32_t id = 0; bool on = false; std::shared_ptr<const std::vector<int16_t>> pcm, pcm2; int fcode = 1; long a = 0, b = 0; int dir = 1; int pct = 100; bool wrap = false; };

class Engine
{
public:
    void setPreview (const std::shared_ptr<const PreviewCmd>& c);       // audio thread: new command (a new id restarts, the same id only changes direction / speed / on)
    void freeTrash();                                                   // message thread: frees the sounds the audio thread has put aside
    static constexpr int kVoices = 24;                 // the S-760 has 24 voices
    void prepare (double sampleRate);
    void setSound (std::shared_ptr<const DiskVolume> v);   // call from the audio thread only (the host side hands it over between blocks)
    void setParts (const PartCfg* p16);
    void setGlobals (const Globals& g);                // audio thread
    void midi (const uint8_t* m, int n);
    // main L/R and the eight individual outputs (a null pointer = that output is not switched on).  All buffers are overwritten.
    void render (float* L, float* R, int n, float** oL, float** oR);
    int activeVoices() const;
    void voicesPerChannel (int* out16) const;           // sounding voices per MIDI channel (Module Monitor)
    void allOff();

private:
    struct Env                                         // level 0 -> 1 (time 1) -> 2 (time 2) -> 3 (time 3), held while the key is down, then -> level 0 (time 4)
    {
        float cur = 0, lv[4] = {}, tm[4] = {}, relTime = 0.01f, from = 1.0f, segFrom = 0, segT = 0;   // segFrom / segT: level at the start of the segment, time in it
        int stage = 0;
        bool rel = false;
        void start (const int* L, const int* T, float minRelease, const float* mul = nullptr);     // mul: factor per time (velocity / key follow)
        void tick (float dt, bool released);           // advances by dt seconds
    };
    struct Voice
    {
        bool on = false, released = false, held = false;
        int ch = 0, note = 0, part = 0;
        const DiskVolume::Smp* s = nullptr;
        double pos = 0, step = 0;                      // position in frames of the sample, increment per output frame
        double stepBase = 0;                           // increment for pitch bend 0
        long loopS = 0, loopE = 0;                     // (unused, kept)
        int mode = 0, dir = 1;                         // loop mode of the sample (0 Forward, 1 Fwd+R, 2 OneShot, 3 Fwd+One, 4 Alt, 5 RevOne, 6 Rev), reading direction
        double sP = 0, l0 = 0, l1 = 0, r0 = 0, r1 = 0; // start, loop start (+ fine), loop end, release loop start (+ fine), release loop end (word addresses)
        float tuneL = 1.0f, tuneR = 1.0f;              // pitch factors inside the loop / release loop (Tune, +-50 cents)
        bool lpOk = false, rlOk = false;               // loop / release loop are usable
        float gl = 0, gr = 0;
        Env tva, tvf;
        bool oneShot = false;
        int out = 0;
        unsigned long long age = 0;
        // TVF: state variable filter
        int fMode = -1; float cut = 127, res = 0, depth = 0; float ic1 = 0, ic2 = 0, fg = 0, fk = 1, fa1 = 0, fa2 = 0, fa3 = 0;
        // LFO
        int lWave = 0; float lRate = 1, lPhase = 0, lDelay = 0, lAge = 0, lPitch = 0, lTvf = 0, lTva = 0, lRnd = 0;
        float lfoPitchMul = 1.0f, lfoCut = 0, lfoAmp = 1.0f;
        // values that are applied every 16 samples (controllers, envelope pitch)
        double semis0 = 0;                             // pitch without bend / controllers / envelope (semitones relative to stepBase)
        int bendUp = 2, bendDown = 2, ctrlSel = 7; int ctl[8][4] = {}; bool prio = false;
        float envPitch = 0;                            // ENV Pitch Depth -63..63 (TVF envelope -> pitch, only with the TVF on)
        float baseGain = 0, basePan = 0, ctlPan = 0, ctlAmp = 1.0f;
        float rvelSensA = 0, rvelSensF = 0;            // R.Velo Sens of TVA / TVF
    };
    double rate = 44100.0;
    std::shared_ptr<const PreviewCmd> pv; uint32_t pvId = 0; bool pvOn = false; double pvPos = 0;      // preview player
    std::shared_ptr<const DiskVolume> vol;
    std::vector<std::shared_ptr<const DiskVolume>> retired;   // earlier sounds that sounding voices still read from (an edit must not cut off a playing note)
    // old sounds / preview commands are not freed in the audio thread (a sound can be 100 MB: freeing it gave peaks in Cubase, user 19.12.):
    // the audio thread puts them into this ring, the message thread frees them (freeTrash)
    static constexpr int kTrash = 64;
    std::shared_ptr<const DiskVolume> trash[kTrash]; std::shared_ptr<const PreviewCmd> trashPv[kTrash];
    struct Idx { std::atomic<int> v { 0 }; Idx() = default; Idx (const Idx&) {} Idx& operator= (const Idx&) { v.store (0); return *this; }   // copyable (tests copy an engine); a copy starts empty
                 int load (std::memory_order o = std::memory_order_seq_cst) const { return v.load (o); } void store (int x, std::memory_order o = std::memory_order_seq_cst) { v.store (x, o); } };
    Idx trW, trR, tpW, tpR;
    void throwAway (std::shared_ptr<const DiskVolume>& p);
    void throwAway (std::shared_ptr<const PreviewCmd>& p);
    PartCfg part[16];
    DiskVolume::Partial monPart;                       // monitor of a sample: a plain partial with that sample in slot 1 (built in setParts)
    Voice v[kVoices];
    bool sustain[16] = {};
    float bend[16] = {};                               // -1..+1 (the bend range of the patch makes semitones)
    float at[16] = {}, mod[16] = {};                   // channel aftertouch / modulation 0..1
    uint8_t cc[16][128] = {};                          // last control change values (Ctrl source of the controller matrix)
    Globals g;
    struct Biquad { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0; float run (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };
    Biquad eqLo[10][2], eqHi[10][2];                   // [0..7] individual outputs 1-8, [8] main L (EQ 1), [9] main R (EQ 2) (GUESS); [..][0/1] left / right channel
    bool eqAct[10] = {};
    void eqSetup();
    unsigned long long clock = 0;
    float atk = 0.002f, rel = 0.0f;
    void noteOn (int ch, int note, int vel);
    void noteOff (int ch, int note, int vel = 64);
    void setPitch (Voice& x) const;
};
}
