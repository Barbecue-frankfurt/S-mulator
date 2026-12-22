#include "S760Engine.h"
#include <algorithm>
#include <cmath>

namespace s760
{
// sampling frequency of a sample record (+0x2c, Table 5 of the MIDI implementation): 0:48k, 1:44.1k, 2:24k, 3:22.05k, 4:30k, 5:15k, 6:32k, 7:16k
static double rateOfCode (int code)
{
    static const double r[8] = { 48000, 44100, 24000, 22050, 30000, 15000, 32000, 16000 };
    return r[code & 7];
}
// TVA times 0-127 -> seconds (guess: exponential, 1.5 ms ... 40 s), levels 0-127 -> gain (squared)
// envelope times (TVA / TVF Time 1-4, after Attack / Release Offset, limited to 0..127): steps of the envelope clock from the OS table at 0xB6B78
// (OS v2.24 code 0x10F94 / 0x10DAB: LD Rx,AB78[2*Time], bank 0x2D).  The clock: HSO channel 0 every 20000 Timer1 counts (OS 0x52D1) = 20 ms at
// 16 MHz (clock frequency GUESS).
static const uint16_t kEnvSteps[128] = {
    0, 0, 0, 0, 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
    13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28,
    29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 42, 44, 46, 48,
    50, 52, 54, 56, 58, 60, 62, 64, 66, 68, 70, 72, 74, 76, 78, 80,
    84, 88, 92, 96, 100, 110, 120, 130, 140, 150, 160, 170, 180, 190, 200, 210,
    220, 230, 240, 250, 260, 270, 280, 290, 300, 310, 320, 330, 340, 350, 360, 370,
    380, 390, 400, 420, 440, 460, 480, 500, 520, 540, 560, 580, 600, 620, 640, 660,
    680, 700, 720, 740, 760, 780, 800, 900, 1000, 1500, 2000, 3000, 4000, 8000, 12000, 16000 };
static float timeOf (int v) { return (float) kEnvSteps[std::max (0, std::min (127, v))] * 0.020f; }
static float lfoTimeOf (int v) { return 0.0015f * std::exp (0.0805f * (float) v); }          // LFO delay (GUESS; the OS uses the exponential table 0xB63EE)

void Engine::Env::start (const int* L, const int* T, float minRelease, const float* mul)
{
    cur = L[0] / 127.0f; stage = 0; rel = false; segFrom = cur; segT = 0;
    for (int k = 0; k < 3; ++k) { lv[k] = L[k + 1] / 127.0f; tm[k] = timeOf (T[k]) * (mul ? mul[k] : 1.0f); }
    lv[3] = L[0] / 127.0f; relTime = std::max (minRelease, timeOf (T[3]) * (mul ? mul[3] : 1.0f));
}

// velocity curves 1-4 of TVA / TVF (manual Adv. p.3-30 / 3-35, pictures only: 1 straight, 2 convex, 3 concave, 4 S-shape; GUESS)
static float velCurve (int type, float x)
{
    switch (type)
    {
        case 2: return std::sqrt (x);
        case 3: return x * x;
        case 4: return x * x * (3.0f - 2.0f * x);
        default: return x;
    }
}
// velocity curve types 1-7 of the MIDI Filter (manual: "how dynamics are affected by note-on velocity"; shapes GUESS): 0 / 1 = as played
static int midiVelCurve (int type, int v)
{
    static const float ex[8] = { 1.0f, 1.0f, 0.5f, 0.7f, 1.4f, 2.0f, 3.0f, 0.0f };      // 7 = fixed 127 (GUESS)
    const int t = std::max (0, std::min (7, type));
    if (t == 7) return 127;
    return std::max (1, std::min (127, (int) std::lround (127.0 * std::pow (v / 127.0, (double) ex[t]))));
}

void Engine::setGlobals (const Globals& n) { g = n; eqSetup(); }

void Engine::eqSetup()                                                                       // low / high shelving filters (RBJ cookbook, slope 1)
{
    auto shelf = [this] (Biquad& b, bool high, float hz, float db)
    {
        const float A = std::pow (10.0f, db / 40.0f), w0 = 6.2831853f * std::min (hz, 0.45f * (float) rate) / (float) rate, cs = std::cos (w0), sn = std::sin (w0);
        const float al = sn / 2.0f * std::sqrt (2.0f), sa = 2.0f * std::sqrt (A) * al;
        float b0, b1, b2, a0, a1, a2;
        if (high) { b0 = A * ((A + 1) + (A - 1) * cs + sa); b1 = -2 * A * ((A - 1) + (A + 1) * cs); b2 = A * ((A + 1) + (A - 1) * cs - sa); a0 = (A + 1) - (A - 1) * cs + sa; a1 = 2 * ((A - 1) - (A + 1) * cs); a2 = (A + 1) - (A - 1) * cs - sa; }
        else      { b0 = A * ((A + 1) - (A - 1) * cs + sa); b1 = 2 * A * ((A - 1) - (A + 1) * cs); b2 = A * ((A + 1) - (A - 1) * cs - sa); a0 = (A + 1) + (A - 1) * cs + sa; a1 = -2 * ((A - 1) + (A + 1) * cs); a2 = (A + 1) + (A - 1) * cs - sa; }
        b.b0 = b0 / a0; b.b1 = b1 / a0; b.b2 = b2 / a0; b.a1 = a1 / a0; b.a2 = a2 / a0;
    };
    for (int o = 0; o < 10; ++o)
    {
        const int e = o < 8 ? o : o - 8;                                                     // main L = EQ 1, main R = EQ 2 (GUESS: the mix leaves through the first pair)
        eqAct[o] = g.eqOn && (g.eqHg[e] != 0 || g.eqLg[e] != 0);
        for (int c = 0; c < 2; ++c) { shelf (eqLo[o][c], false, g.eqLf[e], g.eqLg[e]); shelf (eqHi[o][c], true, g.eqHf[e], g.eqHg[e]); }
    }
}

void Engine::Env::tick (float dt, bool released)
{
    // shapes of the OS envelope (state machine 0x100C7): Time 1 / Time 2 straight, Time 3 and the release curved: target + difference * (rest / n)^2
    if (released)
    {
        if (! rel) { rel = true; from = std::max (cur, 1e-6f); segT = 0; }
        segT += dt;
        const float rest = std::max (0.0f, 1.0f - segT / std::max (relTime, 1e-4f));
        cur = lv[3] + (from - lv[3]) * rest * rest;
        if (rest <= 0.0f) cur = lv[3];
    }
    else if (stage < 3)
    {
        const float target = lv[stage];
        segT += dt;
        const float f = tm[stage] > 0.0f ? std::min (1.0f, segT / tm[stage]) : 1.0f;       // time 0: at once
        if (stage < 2) cur = segFrom + (target - segFrom) * f;
        else { const float rest = 1.0f - f; cur = target + (segFrom - target) * rest * rest; }
        if (f >= 1.0f) { cur = target; ++stage; segFrom = cur; segT = 0; }
    }
}

void Engine::prepare (double sr) { rate = sr > 0 ? sr : 44100.0; allOff(); eqSetup(); retired.reserve (32); }
void Engine::throwAway (std::shared_ptr<const DiskVolume>& p)           // audio thread: no free here (item 63)
{
    if (! p) return;
    const int w = trW.load (std::memory_order_relaxed), nx = (w + 1) % kTrash;
    if (nx == trR.load (std::memory_order_acquire)) return;            // ring full (64 sounds not yet freed): keep p with the caller's reset (rare)
    trash[w] = std::move (p); trW.store (nx, std::memory_order_release);
}
void Engine::throwAway (std::shared_ptr<const PreviewCmd>& p)
{
    if (! p) return;
    const int w = tpW.load (std::memory_order_relaxed), nx = (w + 1) % kTrash;
    if (nx == tpR.load (std::memory_order_acquire)) return;
    trashPv[w] = std::move (p); tpW.store (nx, std::memory_order_release);
}
void Engine::freeTrash()                                                // message thread
{
    for (int r = trR.load (std::memory_order_relaxed); r != trW.load (std::memory_order_acquire); r = (r + 1) % kTrash) { trash[r].reset(); trR.store ((r + 1) % kTrash, std::memory_order_release); }
    for (int r = tpR.load (std::memory_order_relaxed); r != tpW.load (std::memory_order_acquire); r = (r + 1) % kTrash) { trashPv[r].reset(); tpR.store ((r + 1) % kTrash, std::memory_order_release); }
}
void Engine::setSound (std::shared_ptr<const DiskVolume> s)
{
    // an edit of the same sound (same samples) keeps the sounding notes: they go on reading from the old data until they end; a different sound (disk load) stops them
    if (vol && s && vol->samples.size() == s->samples.size() && activeVoices() > 0)
    { if (retired.size() < retired.capacity()) retired.push_back (std::move (vol)); else throwAway (vol); }
    else { allOff(); for (auto& r : retired) throwAway (r); retired.clear(); throwAway (vol); }
    vol = std::move (s);
}
void Engine::setParts (const PartCfg* p)
{
    for (int i = 0; i < 16; ++i)
    {
        if (p[i].patch != part[i].patch || p[i].ch != part[i].ch || p[i].partial != part[i].partial || p[i].sample != part[i].sample || p[i].omni != part[i].omni
            || (p[i].mute && ! part[i].mute))                                                    // a part that was switched off / changed stops sounding at once
            for (auto& x : v) if (x.on && x.part == i) x = Voice();
        part[i] = p[i];
        if (p[i].sample >= 0) { monPart = DiskVolume::Partial(); monPart.smp[0] = p[i].sample; monPart.tvaT[3] = 10; }   // sample monitor: slot 1, release 10 (GUESS), rest default
    }
}
void Engine::allOff() { for (auto& x : v) x = Voice(); for (auto& s : sustain) s = false; }
void Engine::voicesPerChannel (int* o) const { for (int c = 0; c < 16; ++c) o[c] = 0; for (auto& x : v) if (x.on) ++o[x.ch & 15]; }
int Engine::activeVoices() const { int c = 0; for (auto& x : v) c += x.on ? 1 : 0; return c; }

void Engine::setPitch (Voice& x) const
{
    const int c = x.ch & 15;
    const float b = bend[c];
    double semis = (b >= 0 ? b * (float) x.bendUp : b * (float) x.bendDown) + g.tune / 100.0;          // patch bend range (manual Adv. p.3-19), Master Tune
    const float src[4] = { b, at[c], mod[c], cc[c][x.ctrlSel & 127] / 127.0f };
    float a = 0; for (int k = 0; k < 4; ++k) a += (float) x.ctl[0][k] / 63.0f * src[k];
    semis += a * 12.0;                                                                       // controller matrix row Pitch: +-1 octave at 63 (GUESS)
    if (x.envPitch != 0 && x.fMode >= 0) semis += (x.envPitch > 0 ? 24.0 : 48.0) * x.envPitch / 63.0 * x.tvf.cur;   // manual: +63 / level 127 = 2 octaves up, -63 = 4 octaves down
    x.step = x.stepBase * std::pow (2.0, (x.semis0 + semis) / 12.0);
}

void Engine::noteOn (int ch, int note, int vel)
{
    if (! vol || vel <= 0) return;
    const auto& d = *vol;
    vel = midiVelCurve (g.mf[8][ch & 15], vel);                                               // MIDI Filter: velocity curve type of the channel
    auto rnd = [this] { clock = clock * 6364136223846793005ull + 1442695040888963407ull; return (float) (clock >> 40) / 16777216.0f; };   // 0..1
    for (int pi = 0; pi < 16; ++pi)
    {
        const auto& pc = part[pi];
        const bool direct = pc.partial >= 0 || pc.sample >= 0;                                  // monitor of a partial / sample: no patch, all keys
        if ((! direct && (pc.patch < 0 || pc.patch >= (int) d.patchKey.size())) || pc.mute || (! pc.omni && pc.ch - 1 != ch) || note < 21 || note > 108) continue;
        if (note < pc.lo || note > pc.hi) continue;                                          // key range of the part (Perform Play page 6)
        float zone = 1.0f;                                                                   // positional crossfade: fade widths from L.P / U.P
        if (pc.lw > 0 && note < pc.lo + pc.lw) zone *= (float) (note - pc.lo + 1) / (float) (pc.lw + 1);
        if (pc.uw > 0 && note > pc.hi - pc.uw) zone *= (float) (pc.hi - note + 1) / (float) (pc.uw + 1);
        const auto pi2 = ! direct && (size_t) pc.patch < d.patchInfo.size() ? d.patchInfo[(size_t) pc.patch] : DiskVolume::PatchInfo();
        const int key = std::max (0, std::min (127, note + 12 * pi2.octave));                // Octave Shift moves the received note numbers (manual Adv. p.3-2)
        if (key < 21 || key > 108) continue;
        const int partial = pc.sample >= 0 ? -2 : pc.partial >= 0 ? pc.partial : d.patchKey[(size_t) pc.patch][(size_t) (key - 21)];
        if (partial != -2 && (partial < 0 || partial >= (int) d.partials.size())) continue;
        const auto& pa = partial == -2 ? monPart : d.partials[(size_t) partial];
        // SMT: velocity, or (SMT V.Ctrl Off) the controller chosen with SMT Ctrl Sel of the patch (manual Adv. p.3-18 / 3-23; scaling GUESS)
        int sx = vel;
        if (! pa.smtVel && pi2.smtSel >= 0)
        {
            const int c = ch & 15;
            const float src = pi2.smtSel == 0 ? (bend[c] + 1.0f) * 0.5f : pi2.smtSel == 1 ? at[c] : pi2.smtSel == 2 ? mod[c] : cc[c][pi2.ctrlSel & 127] / 127.0f;
            const float sens = (float) pi2.smtSens / 63.0f;
            sx = std::max (1, std::min (127, (int) std::lround (sens >= 0 ? 1.0f + 126.0f * src * sens + 126.0f * (1.0f - sens) * (float) vel / 127.0f : 127.0f + 126.0f * src * sens)));
        }
        for (int sl = 0; sl < 4; ++sl)
        {
            const int si = pa.smp[sl];
            if (si < 0 || si >= (int) d.samples.size() || sx < pa.velLo[sl] || sx > pa.velHi[sl]) continue;
            const auto& sm = d.samples[(size_t) si];
            if (sm.pcm.size() < 8 || sm.haveBlocks == 0) continue;
            float smt = 1.0f;                                                                // SMT fade widths F.L / F.H (manual Adv. p.3-24)
            if (pa.fadeL[sl] > 0 && sx < pa.velLo[sl] + pa.fadeL[sl]) smt *= (float) (sx - pa.velLo[sl] + 1) / (float) (pa.fadeL[sl] + 1);
            if (pa.fadeH[sl] > 0 && sx > pa.velHi[sl] - pa.fadeH[sl]) smt *= (float) (pa.velHi[sl] - sx + 1) / (float) (pa.fadeH[sl] + 1);
            Voice* f = nullptr;                                             // free voice, else steal (Patch Priority On is never stolen; all On = first-note priority, manual Adv. p.3-2)
            for (auto& x : v) if (! x.on) { f = &x; break; }
            if (! f) for (auto& x : v) if (x.released && ! x.prio && (! f || x.age < f->age)) f = &x;
            if (! f) for (auto& x : v) if (! x.prio && (! f || x.age < f->age)) f = &x;
            if (! f) continue;
            Voice n;
            n.on = true; n.ch = ch; n.note = note; n.part = pi; n.s = &sm; n.age = ++clock; n.prio = pi2.prio != 0;
            const long N = (long) sm.pcm.size();
            // pitch: key follow of the SMT slot (K.F, 8 = normal, 0 = off; 1/8 steps) around the original key of the sample + slot tune + Partial Common coarse / fine
            // (record 0x2d / 0x2e) + patch tune; Analog Feel: a small random detune per note (manual Adv. p.3-2; up to +-12 cents at 127, GUESS)
            const float af = pi2.analog > 0 ? (rnd() * 2.0f - 1.0f) * 12.0f * (float) pi2.analog / 127.0f : 0.0f;
            n.semis0 = (double) (key - sm.key) * (double) pa.kf[sl] / 8.0 + (pa.tune[sl] + pa.coarse * 100 + pa.fine + pi2.tune + af) / 100.0;
            n.stepBase = rateOfCode (sm.fcode) / rate;
            n.bendUp = pi2.bendUp; n.bendDown = pi2.bendDown; n.ctrlSel = pi2.ctrlSel;
            for (int r = 0; r < 8; ++r) for (int c = 0; c < 4; ++c) n.ctl[r][c] = DiskVolume::kCtlOff[r][c] ? pi2.ctl[r][c] : 0;
            n.envPitch = (float) pa.tvfPitch;
            n.mode = std::max (0, std::min (6, sm.loopMode));                                                  // loop modes: Advanced Operation p.3-48 / 3-68
            if (pi2.oneShot) n.mode = (n.mode == 5 || n.mode == 6) ? 5 : 2;                                    // patch 1Shot Mode: every sample once (Rev / RevOne -> RevOne; OP-760-1 manual Ver.2 p.1-6)
            n.oneShot = n.mode == 2 || n.mode == 5;
            n.sP = (double) std::max (0L, std::min (N - 1, sm.startW));
            n.l0 = (double) sm.susS + sm.lpFine / 256.0; n.l1 = (double) std::min (N - 1, sm.susE);
            n.r0 = (double) sm.relS + sm.rlFine / 256.0; n.r1 = (double) std::min (N - 1, sm.relE < 0 ? N - 1 : sm.relE);
            n.lpOk = n.l1 > n.l0 + 16 && n.l0 >= n.sP; n.rlOk = n.r1 > n.r0 + 16;
            n.tuneL = (float) std::pow (2.0, sm.lpTune / 1200.0); n.tuneR = (float) std::pow (2.0, sm.rlTune / 1200.0);
            n.pos = n.sP; n.dir = 1;
            switch (d.keyOnMode)                                                                                   // Key On Mode of the Loop page: the sound starts at the point being checked
            {
                case 1: if (n.lpOk) n.pos = n.l0; break;                                                          // KeyLp: only the loop area
                case 2: n.pos = n.l1; n.lpOk = false; break;                                                      // KeyEnd: from the loop end to the end of the data
                case 3: if (n.rlOk) { n.pos = n.r0; n.mode = 7; n.lpOk = false; } break;                          // KeyR-L: only the release loop area
                case 4: n.pos = n.r1; n.lpOk = false; n.rlOk = false; break;                                      // KeyR-E: from the release loop end to the end
                case 5: n.pos = (double) std::max (0L, std::min (N - 1, d.keyFrom)); n.l1 = (double) std::min (N - 1, d.keyTo < 0 ? N - 1 : d.keyTo); n.lpOk = false; n.rlOk = false; n.mode = 2; n.oneShot = true; break;   // KeyF-T: From .. To once (manual Adv. 3-56)
                case 6: n.pos = (double) std::max (0L, std::min (N - 1, d.keyTo < 0 ? N - 1 : d.keyTo)); n.lpOk = false; n.rlOk = false; n.mode = 2; n.oneShot = true; n.l1 = (double) (N - 1); break;   // KeyTo: To .. end of the data
                default: break;
            }
            if (n.mode == 5 || n.mode == 6) { n.pos = n.lpOk || n.l1 > n.sP ? n.l1 : (double) (N - 1); n.dir = -1; }                 // reverse modes start at the loop end
            const float x01 = (float) vel / 127.0f;
            // envelope times: Time-Vel Sens shortens / lengthens Time 1 with the velocity, Time KF all four times relative to the KF point (manual Adv. p.3-32 / 3-37;
            // amounts from the OS code, below). Patch Attack / Release offsets: TVA Time 1 / Time 4 (manual Adv. p.3-2).
            auto off = [] (int v, int o) { return std::max (0, std::min (127, v + o)); };
            int aT[4], fT[4];
            for (int k = 0; k < 4; ++k) { aT[k] = pa.tvaT[k]; fT[k] = pa.tvfT[k]; }
            aT[0] = off (aT[0], pi2.attack); aT[3] = off (aT[3], pi2.release);
            float mA[4], mF[4];
            // Time KF (OS v2.24 0x1113C TVA / 0x10EA8 TVF): x = (KF point - key) * TimeKF / 32 + 108, 0..131; factor 2^((x - 108) / 12), at most 0x6800 / 0x4000 = 1.625 (all four times)
            auto timeKf = [] (int kfPt, int k, int tkf) { const int x = std::max (0, std::min (131, (kfPt - k) * tkf / 32 + 108)); return std::min (1.625f, std::pow (2.0f, (float) (x - 108) / 12.0f)); };
            // Time-Vel Sens (OS: TVA byte 0x62, TVF 0x50; Time 1 only): i = 64 - TimeVel * (velocity - 64) / 64, factor i / 64 (i = 0 -> 1/128)
            auto timeVel = [] (int tv, int vl) { const int i = std::max (0, std::min (127, 64 - tv * (vl - 64) / 64)); return i == 0 ? 1.0f / 128.0f : (float) i / 64.0f; };
            const float kfA = timeKf (pa.tvaKfPt, key, pa.tvaKeyF), kfF = timeKf (pa.tvfKfPt, key, pa.tvfKeyF);
            for (int k = 0; k < 4; ++k) { mA[k] = kfA; mF[k] = kfF; }
            mA[0] *= timeVel (pa.tvaTimeVel, vel);
            mF[0] *= timeVel (pa.tvfTimeVel, vel);
            n.tva.start (pa.tvaL, aT, 0.008f, mA);
            n.tvf.start (pa.tvfL, fT, 0.008f, mF);
            n.rvelSensA = (float) pa.tvaRVel; n.rvelSensF = (float) pa.tvfRVel;
            // TVF: cutoff + Cutoff Offset + cutoff velocity sens + velocity curve (type 1 = no effect) + Cutoff KF (63 = follows the keys 1:1, GUESS); resonance + Reso Offset
            n.fMode = pa.tvfMode;
            float cut = (float) pa.tvfCut + (float) pi2.cutoff + (float) pa.tvfVel * (vel - 64) / 127.0f + (float) pa.tvfCutKF / 63.0f * (float) (key - pa.tvfKfPt) * 127.0f / 120.0f;
            if (pa.tvfCurve > 1) cut += (float) std::max (-63, std::min (63, pa.tvfCurveSens + pi2.vsens)) / 63.0f * 64.0f * (velCurve (pa.tvfCurve, x01) - 0.5f) * 2.0f;
            n.cut = std::max (0.0f, std::min (127.0f, cut));
            n.res = (float) off (pa.tvfRes, pi2.reso); n.depth = (float) pa.tvfDepth;
            // LFO: Rate Detune varies the rate per note, Delay KF the delay along the keyboard (GUESS: around C4)
            n.lWave = pa.lfoWave; n.lRate = 0.1f * std::pow (2.0f, pa.lfoRate / 127.0f * 7.6f) * (1.0f + (rnd() * 2.0f - 1.0f) * 0.2f * (float) pa.lfoDetune / 127.0f);
            n.lDelay = pa.lfoDelay > 0 ? lfoTimeOf (pa.lfoDelay) * std::pow (2.0f, -(float) pa.lfoKF / 63.0f * (float) (key - 60) / 24.0f) : 0.0f;
            n.lPitch = (float) pa.lfoPitch / 63.0f; n.lTvf = (float) pa.lfoTvf / 63.0f; n.lTva = (float) pa.lfoTva / 63.0f;
            n.lPhase = pa.lfoSync ? 0.0f : 0.25f * (float) (clock % 4);
            // TVA level: velocity curve 1-4 with Vel-C.Sens + Velocity Sens Offset of the patch (0 = curve as set, -63 = no velocity, +63 = stronger), Level KF
            const float vsn = std::max (0.0f, std::min (2.0f, 1.0f + (float) (pa.tvaCurveSens + pi2.vsens) / 63.0f));
            const float vg = std::max (0.0f, 1.0f - vsn * (1.0f - velCurve (pa.tvaCurve, x01)));
            const float lkf = std::pow (2.0f, (float) pa.tvaLevelKF / 63.0f * (float) (key - pa.tvaKfPt) / 24.0f);
            const float lg = (float) pc.lev / 127.0f * (float) pa.slotLevel[sl] / 127.0f * (float) pa.level / 127.0f * (float) pi2.level / 127.0f;
            const int sp = pa.slotPan[sl] >= -32 && pa.slotPan[sl] <= 32 ? pa.slotPan[sl] : (int) (rnd() * 65.0f) - 32;     // 33-38 Random / Key / LFO / Alternate: GUESS random
            const int ppn = pa.pan >= -32 && pa.pan <= 32 ? pa.pan : 0;
            n.basePan = std::max (-1.0f, std::min (1.0f, (pc.pan + pi2.pan + ppn + sp) / 32.0f));
            n.baseGain = 0.5f * vg * lg * std::min (4.0f, lkf) * smt * zone;
            { const float a = 0.5f * 3.14159265f * (n.basePan + 1.0f) * 0.5f; n.gl = n.baseGain * std::cos (a) * 1.4142f; n.gr = n.baseGain * std::sin (a) * 1.4142f; }
            // output: part out, -1 = the patch's out assign, -P- (12) of the patch = the partial's (Table 2-1 / 3 / 4)
            int out = pc.out;
            if (out < 0) out = pi2.outA;
            if (out >= 12) out = pa.outA;
            n.out = std::max (0, std::min (11, out));
            n.held = false;
            setPitch (n);
            *f = n;
        }
    }
}

void Engine::noteOff (int ch, int note, int vel)
{
    for (auto& x : v)
        if (x.on && ! x.released && x.ch == ch && x.note == note)
        {
            // R.Velo Sens: the release time (Time 4) follows the release velocity; 64 = as set (manual Adv. p.3-33; amount GUESS)
            // OS 0xB5E7: release steps * (64 + R.Velo * x / 63) / 64; x = 64 - note-off velocity (GUESS: which value the OS takes, and its sign)
            x.tva.relTime *= std::max (0.05f, (64.0f + x.rvelSensA * (float) (64 - vel) / 63.0f) / 64.0f);
            x.tvf.relTime *= std::max (0.05f, (64.0f + x.rvelSensF * (float) (64 - vel) / 63.0f) / 64.0f);
            if (sustain[ch & 15]) x.held = true; else x.released = true;
        }
}

void Engine::midi (const uint8_t* m, int n)
{
    if (n < 1 || m[0] < 0x80 || m[0] >= 0xf0) return;
    const int ch = m[0] & 15, t = m[0] & 0xf0, a = n > 1 ? m[1] & 127 : 0, b = n > 2 ? m[2] & 127 : 0;
    if (t == 0x90 && b > 0) noteOn (ch, a, b);
    else if (t == 0x80 || t == 0x90) noteOff (ch, a, t == 0x80 ? (b > 0 ? b : 64) : 64);
    else if (t == 0xe0) { if (g.mf[1][ch]) { bend[ch] = (float) (((b << 7) | a) - 8192) / 8192.0f; for (auto& x : v) if (x.on && x.ch == ch) setPitch (x); } }   // MIDI Filter Bend
    else if (t == 0xd0) { if (g.mf[4][ch] == 1) at[ch] = a / 127.0f; }                       // A.T: C = channel aftertouch
    else if (t == 0xa0) { if (g.mf[4][ch] == 2) at[ch] = b / 127.0f; }                       // P = polyphonic aftertouch (GUESS: the last key pressure of the channel)
    else if (t == 0xb0)
    {
        cc[ch][a] = (uint8_t) b;
        if (a == 1) { if (g.mf[2][ch]) mod[ch] = b / 127.0f; }                                // MIDI Filter Mod
        else if (a == 64 && ! g.mf[3][ch]) {}                                                 // MIDI Filter Hold: blocked
        else if (a == 64)
        {
            sustain[ch] = b >= 64;
            if (! sustain[ch]) for (auto& x : v) if (x.on && x.ch == ch && x.held) { x.held = false; x.released = true; }
        }
        else if (a == 123 || a == 120) { for (auto& x : v) if (x.on && x.ch == ch) { if (a == 120) x = Voice(); else x.released = true; } }
        else if (a == 121) { bend[ch] = 0; sustain[ch] = false; at[ch] = 0; mod[ch] = 0; }
        // CC 7 / 10 are not used here: level and pan of a part are set on the screen (Perform Play)
    }
}

void Engine::setPreview (const std::shared_ptr<const PreviewCmd>& c)
{
    if (! c || ! c->on || ! c->pcm) { pvOn = false; if (c) { throwAway (pv); pv = c; } return; }
    if (c->id != pvId || ! pvOn) { pvId = c->id; pvPos = (double) (c->dir >= 0 ? c->a : c->b); }
    throwAway (pv); pv = c; pvOn = true;
}

void Engine::render (float* L, float* R, int n, float** oL, float** oR)
{
    std::fill (L, L + n, 0.0f); std::fill (R, R + n, 0.0f);
    if (! retired.empty() && activeVoices() == 0) { for (auto& r : retired) throwAway (r); retired.clear(); }
    for (int o = 0; o < 8; ++o) if (oL && oL[o]) { std::fill (oL[o], oL[o] + n, 0.0f); std::fill (oR[o], oR[o] + n, 0.0f); }
    const float dt = 1.0f / (float) rate;
    for (auto& x : v)
    {
        if (! x.on) continue;
        float* dl = L; float* dr = R;
        if (x.out >= 4 && oL && oL[x.out - 4]) { dl = oL[x.out - 4]; dr = oR[x.out - 4]; }
        const auto& pcm = x.s->pcm; const long N = (long) pcm.size();
        for (int i = 0; i < n; ++i)
        {
            x.tva.tick (dt, x.released);                                            // note off: TVA and TVF always go to release, OneShot samples too (OS 0xB4E0)
            if (x.released && x.tva.cur <= x.tva.lv[3] + 1e-5f) { x.on = false; break; }
            x.tvf.tick (dt, x.released);
            if ((i & 15) == 0)                                                    // LFO, filter and pitch are updated every 16 samples
            {
                const float step16 = 16.0f * dt;
                // controller matrix of the patch (rows Pitch, TVF, TVA, LFO Rate, LFO Pitch, LFO TVF, LFO TVA, PAN; columns Bend, A.T, Mod, Ctrl; manual Adv. p.3-19; amounts GUESS)
                const int c = x.ch & 15;
                const float src[4] = { bend[c], at[c], mod[c], cc[c][x.ctrlSel & 127] / 127.0f };
                float am[8] = {};
                for (int r = 1; r < 8; ++r) for (int k = 0; k < 4; ++k) if (x.ctl[r][k]) am[r] += (float) x.ctl[r][k] / 63.0f * src[k];
                x.lAge += step16; x.lPhase += x.lRate * std::pow (2.0f, am[3] * 2.0f) * step16; x.lPhase -= std::floor (x.lPhase);
                float w = 0;
                switch (x.lWave)
                {
                    case 0: w = std::sin (6.2831853f * x.lPhase); break;
                    case 1: w = x.lPhase < 0.5f ? 4.0f * x.lPhase - 1.0f : 3.0f - 4.0f * x.lPhase; break;
                    case 2: w = 2.0f * x.lPhase - 1.0f; break;
                    case 3: w = 1.0f - 2.0f * x.lPhase; break;
                    case 4: w = x.lPhase < 0.5f ? 1.0f : -1.0f; break;
                    case 5: if (x.lPhase < x.lRate * step16) x.lRnd = (float) ((clock = clock * 6364136223846793005ull + 1442695040888963407ull) >> 40) / 8388608.0f - 1.0f; w = x.lRnd; break;
                    case 6: w = std::min (1.0f, x.lAge * x.lRate); break;
                    default: w = -std::min (1.0f, x.lAge * x.lRate); break;
                }
                const float fade = x.lDelay > 0 ? std::min (1.0f, std::max (0.0f, (x.lAge - x.lDelay) / 0.2f)) : 1.0f;      // after the delay the LFO fades in
                w *= fade;
                const float lp = x.lPitch + am[4], lf = x.lTvf + am[5], la = x.lTva + am[6];
                x.lfoPitchMul = lp != 0 ? std::pow (2.0f, lp * w * 0.5f) : 1.0f;                                        // +-6 semitones at depth 63 (guess)
                x.lfoCut = lf * w * 64.0f + am[1] * 64.0f;                                                                 // + controller TVF row
                x.lfoAmp = std::max (0.0f, (1.0f + la * w * 0.5f) * (1.0f + am[2]));                                       // + controller TVA row
                if (am[7] != 0 || x.ctlPan != 0)                                                                           // controller PAN row
                {
                    x.ctlPan = am[7];
                    const float pn = std::max (-1.0f, std::min (1.0f, x.basePan + am[7])), a = 0.5f * 3.14159265f * (pn + 1.0f) * 0.5f;
                    x.gl = x.baseGain * std::cos (a) * 1.4142f; x.gr = x.baseGain * std::sin (a) * 1.4142f;
                }
                setPitch (x);                                                                                              // bend, controllers, envelope pitch
                if (x.fMode >= 0)
                {
                    const float cv = std::max (0.0f, std::min (127.0f, x.cut + x.depth / 63.0f * 127.0f * x.tvf.cur + x.lfoCut));
                    const float hz = std::min (0.45f * (float) rate, 20.0f * std::pow (2.0f, cv * 10.0f / 127.0f));
                    x.fg = std::tan (3.14159265f * hz / (float) rate);
                    x.fk = 1.0f / (0.7f + x.res / 127.0f * 9.0f);
                    x.fa1 = 1.0f / (1.0f + x.fg * (x.fg + x.fk)); x.fa2 = x.fg * x.fa1; x.fa3 = x.fg * x.fa2;
                }
            }
            long i0 = (long) x.pos;
            if (i0 < 0 || x.pos >= (double) (N - 1)) { x.on = false; break; }
            const double fr = x.pos - (double) i0;
            long i1 = i0 + 1;
            if (i1 >= N) i1 = N - 1;
            float s = (float) ((pcm[(size_t) i0] * (1.0 - fr) + pcm[(size_t) i1] * fr) / 32768.0);
            if (x.fMode >= 0)                                                 // TVF: 0 low pass, 1 band pass, 2 high pass
            {
                const float v3 = s - x.ic2, v1 = x.fa1 * x.ic1 + x.fa2 * v3, v2 = x.ic2 + x.fa2 * x.ic1 + x.fa3 * v3;
                x.ic1 = 2.0f * v1 - x.ic1; x.ic2 = 2.0f * v2 - x.ic2;
                s = x.fMode == 0 ? v2 : x.fMode == 1 ? v1 : s - x.fk * v1 - v2;
            }
            s *= x.tva.cur * x.tva.cur * x.lfoAmp;
            dl[i] += s * x.gl; dr[i] += s * x.gr;
            {   // advance (the loop modes of the manual): tune inside the loop / release loop, wrap, bounce, stop
                const bool inL = ! x.released && x.lpOk && x.pos >= x.l0 && x.pos <= x.l1, inR = x.released && x.rlOk && x.pos >= x.r0;
                x.pos += x.dir * x.step * x.lfoPitchMul * (inL ? x.tuneL : inR ? x.tuneR : 1.0f);
                switch (x.mode)
                {
                    case 0: if (x.lpOk && x.pos >= x.l1) x.pos -= x.l1 - x.l0; break;                                                          // Forward: loops on after the note-off too (manual Adv. p.3-68: no change at note-off; only Fwd+R / Fwd+One change)
                    case 1: if (! x.released) { if (x.lpOk && x.pos >= x.l1) x.pos -= x.l1 - x.l0; }                                             // Fwd+R: after the note-off to the release loop end, then repeating the release loop
                            else if (x.rlOk && x.pos >= x.r1) x.pos -= x.r1 - x.r0; break;
                    case 2: if (x.pos >= (x.l1 > x.sP ? x.l1 : (double) (N - 1))) x.on = false; break;                                           // OneShot: Start -> Loop End once
                    case 3: if (! x.released) { if (x.lpOk && x.pos >= x.l1) x.pos -= x.l1 - x.l0; }                                             // Fwd+One: loop; after the note-off once on to the release loop end
                            else if (x.pos >= (x.r1 > x.l0 ? x.r1 : (double) (N - 1))) x.on = false; break;
                    // Alt: back and forth between loop end and loop start, after the note-off too - the TVA release ends the note (manual Adv. 3-69 names no note-off change; user 19.12. 17:45: Partial 15 of L701 was cut off)
                    case 4: if (x.lpOk) { if (x.dir > 0 && x.pos >= x.l1) { x.pos = 2 * x.l1 - x.pos; x.dir = -1; } else if (x.dir < 0 && x.pos <= x.l0) { x.pos = 2 * x.l0 - x.pos; x.dir = 1; } } break;
                    case 7: if (x.pos >= x.r1) x.pos -= x.r1 - x.r0; break;                                                                      // key on mode KeyR-L: the release loop repeats
                    case 5: if (x.pos <= x.sP) x.on = false; break;                                                                               // RevOne: Loop End -> Start once, backwards
                    case 6: if (x.pos <= x.sP) { if (x.lpOk) x.pos = x.l0; else x.on = false; } break;                                            // Rev: backwards, then again from the loop start to the start - after the note-off too (manual Adv. 3-69; rule 4)
                }
                if (! x.on) break;
            }
        }
    }
    {   // Perform EQ per output jack (main mix: EQ 1 / 2, GUESS) and Master Level (System Parameter)
        const float ml = (float) g.level / 127.0f;
        auto eq = [&] (int o, float* l, float* r)
        {
            if (! l) return;
            if (eqAct[o]) for (int i = 0; i < n; ++i) { l[i] = eqHi[o][0].run (eqLo[o][0].run (l[i])); r[i] = eqHi[o][1].run (eqLo[o][1].run (r[i])); }
            if (ml < 0.9999f) for (int i = 0; i < n; ++i) { l[i] *= ml; r[i] *= ml; }
        };
        if (eqAct[8] || eqAct[9])
        {
            for (int i = 0; i < n; ++i) { L[i] = eqHi[8][0].run (eqLo[8][0].run (L[i])); R[i] = eqHi[9][1].run (eqLo[9][1].run (R[i])); }
        }
        if (ml < 0.9999f) for (int i = 0; i < n; ++i) { L[i] *= ml; R[i] *= ml; }
        for (int o = 0; o < 8; ++o) if (oL && oL[o]) eq (o, oL[o], oR[o]);
    }
    if (pvOn && pv && pv->pcm)                                                                       // preview player (Loop & Smoothing): linear interpolation, speed in percent of the original pitch
    {
        const auto& pcm = *pv->pcm; const long N = (long) pcm.size();
        const double stp = rateOfCode (pv->fcode) / rate * (double) pv->pct / 100.0 * (double) (pv->dir >= 0 ? 1 : -1);
        const double a = (double) pv->a, b = (double) pv->b;
        for (int i = 0; i < n && pvOn; ++i)
        {
            const long i0 = (long) pvPos;
            if (i0 < 0 || i0 >= N) { pvOn = false; break; }
            const double fr = pvPos - (double) i0;
            const double s0 = pcm[(size_t) i0], s1 = i0 + 1 < N ? pcm[(size_t) i0 + 1] : s0;
            const float o = (float) ((s0 + (s1 - s0) * fr) / 32768.0) * 0.5f;
            if (pv->pcm2)                                                                            // Stereo (user 11.12.): the -L sample plays left, the -R partner right
            {
                const auto& p2 = *pv->pcm2; const long N2 = (long) p2.size();
                const double t0 = i0 < N2 ? p2[(size_t) i0] : 0.0, t1 = i0 + 1 < N2 ? p2[(size_t) i0 + 1] : t0;
                L[i] += o; R[i] += (float) ((t0 + (t1 - t0) * fr) / 32768.0) * 0.5f;
            }
            else { L[i] += o; R[i] += o; }
            pvPos += stp;
            if (pvPos >= b && stp > 0) { if (pv->wrap && b > a) pvPos = a + (pvPos - b); else pvOn = false; }
            else if (pvPos <= a && stp < 0) { if (pv->wrap && b > a) pvPos = b - (a - pvPos); else pvOn = false; }
        }
    }
}
}
