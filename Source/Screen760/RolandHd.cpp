#include "RolandHd.h"
#include <algorithm>
#include <map>
#include <cstring>

namespace s760
{
namespace
{
constexpr uint64_t kCat = 0xa0800, kVolT = 0x10d800, kPerfT = 0x115800, kPatchT = 0x155800, kPartT = 0x1d5800, kSmpT = 0x255800, kWave = 0x2b1000;
constexpr uint64_t kCatSmp = 0xcd800, kBlockB = 9216;
inline int u16 (const uint8_t* p) { return p[0] | (p[1] << 8); }
inline long w24 (const uint8_t* p) { return (long) (p[1] | (p[2] << 8) | (p[3] << 16)); }     // word address in bytes 1-3 of a 4 byte field (as on the floppy)
std::string str16 (const uint8_t* p) { std::string s; for (int i = 0; i < 16; ++i) { const char c = (char) p[i]; s += (c >= 32 && c < 127) ? c : ' '; } while (! s.empty() && s.back() == ' ') s.pop_back(); return s; }
double rateOf (int code) { return code == 1 ? 44100.0 : code == 2 ? 32000.0 : 48000.0; }             // as the floppy reader (fitted to a real S-760)
}

bool RolandHd::open (Reader r, uint64_t bytes)
{
    read = std::move (r); size = bytes; vols.clear(); label.clear(); for (auto& c : itemCached) c = false;
    uint8_t h[0x200];
    if (! read || size < kWave || ! read (0, sizeof h, h)) return false;
    if (h[4] != 'S' || h[5] != '7' || h[6] != '7' || h[7] != '0' || h[0x103] != ':') return false;
    label.assign ((const char*) h + 0x104, 12);
    for (auto& c : label) if ((unsigned char) c < 32 || (unsigned char) c > 126) c = ' ';
    nVol = std::min (128, u16 (h + 0x114)); nPerf = std::min (512, u16 (h + 0x116)); nPatch = std::min (1024, u16 (h + 0x118));
    nPartial = std::min (4096, u16 (h + 0x11a)); nSample = std::min (8192, u16 (h + 0x11c));
    auto& t = tab;
    auto get = [&] (std::vector<uint8_t>& v, uint64_t at, size_t n) { v.assign (n, 0xff); return n == 0 || read (at, n, v.data()); };
    if (! get (t.vol, kVolT, (size_t) nVol * 0x100) || ! get (t.perf, kPerfT, (size_t) nPerf * 0x200) || ! get (t.patch, kPatchT, (size_t) nPatch * 0x200)
        || ! get (t.part, kPartT, (size_t) nPartial * 0x80) || ! get (t.smp, kSmpT, (size_t) nSample * 0x30) || ! get (t.cat, kCatSmp, (size_t) nSample * 0x20)) return false;
    long usedBlocks = 0;
    for (int s = 0; s < nSample; ++s) usedBlocks += u16 (&t.cat[(size_t) s * 0x20 + 0x1e]);
    const uint32_t cap = (uint32_t) h[0x110] | ((uint32_t) h[0x111] << 8) | ((uint32_t) h[0x112] << 16) | ((uint32_t) h[0x113] << 24);
    freeSec = std::max (0.0, ((double) cap * 512.0 - (double) usedBlocks * kBlockB) / 88200.0);   // (fallback)
    { uint8_t f[4]; if (read (0x80800, 4, f) && u16 (f) == 0xfffa) freeSec = u16 (f + 2) / 10.0; }      // measured 18.12.: FAT entry 1 = free wave blocks, the S-760 shows them / 10 as seconds
    for (int v = 0; v < nVol; ++v)
    {
        DiskVolume dv; loadVolume (v, dv, false);
        Vol x; const std::string n = str16 (&t.vol[(size_t) v * 0x100]); x.id = n.substr (0, std::min<size_t> (3, n.size())); x.name = n.size() > 4 ? n.substr (4) : ""; x.sec = dv.usedSec;
        vols.push_back (x);
    }
    return true;
}

bool RolandHd::loadVolume (int vi, DiskVolume& out, bool waves) const
{
    if (vi < 0 || vi >= nVol) { out = DiskVolume(); return false; }
    const uint8_t* vr = &tab.vol[(size_t) vi * 0x100];
    std::vector<int> seed;
    for (int k = 0; k < 0x70; ++k) { const int p = u16 (vr + 0x20 + 2 * k); if (p == 0xffff) break; seed.push_back (p); }
    loadItems (1, seed, out, waves);
    { const std::string n = str16 (vr); out.id = n.substr (0, std::min<size_t> (3, n.size())); out.name = n.size() > 4 ? n.substr (4) : ""; }
    return true;
}

bool RolandHd::loadItems (int tg, const std::vector<int>& items, DiskVolume& out, bool waves) const
{
    out = DiskVolume();
    const auto& t = tab;
    std::vector<int> perfs, patches, parts, smps; std::map<int, int> pm, tm, am, sm;
    auto take = [] (std::vector<int>& list, std::map<int, int>& mp, int g) { const auto it = mp.find (g); if (it != mp.end()) return it->second; mp[g] = (int) list.size(); list.push_back (g); return (int) list.size() - 1; };
    for (int i : items)
    {
        if ((tg == 1 || tg == 7) && i >= 0 && i < nPerf) take (perfs, pm, i);
        if ((tg == 2 || tg == 6) && i >= 0 && i < nPatch) take (patches, tm, i);
        if ((tg == 3 || tg == 5) && i >= 0 && i < nPartial) take (parts, am, i);
        if (tg == 4 && i >= 0 && i < nSample) take (smps, sm, i);
    }
    const bool chain = tg <= 4;                                   // PrPM / PaPM / PfPM: only the parameters of the item (manual Advanced p.3-70)
    if (chain)
    for (int p : perfs) for (int q = 0; q < 16; ++q) { const int pa = u16 (&t.perf[(size_t) p * 0x200 + 0x100 + 2 * q]); if (pa != 0xffff && pa < nPatch) take (patches, tm, pa); }
    if (chain) for (int pa : patches) for (int k = 0; k < 88; ++k) { const int x = u16 (&t.patch[(size_t) pa * 0x200 + 0x100 + 2 * k]); if (x != 0xffff && x < nPartial) take (parts, am, x); }
    if (chain) for (int x : parts) for (int k = 0; k < 4; ++k) { const int s = u16 (&t.part[(size_t) x * 0x80 + 0x10 + 0x10 * k]); if (s != 0xffff && s < nSample) take (smps, sm, s); }
    // samples
    for (int s : smps)
    {
        const uint8_t* o = &t.smp[(size_t) s * 0x30];
        DiskVolume::Smp m;
        for (int k = 0; k < 16; ++k) { const char ch = (char) o[k]; m.name += (ch >= 32 && ch < 127) ? ch : ' '; }
        m.sec = (w24 (o + 0x20) > w24 (o + 0x10) ? (double) (w24 (o + 0x20) - w24 (o + 0x10)) : 0.0) / rateOf (o[0x2c] & 15);
        m.key = o[0x2d] & 0x7f; m.fcode = o[0x2c] & 15; m.loopMode = o[0x24]; m.blocks = o[0x2a] | (o[0x2b] << 8);
        m.words = w24 (o + 0x20) + 1; m.susS = w24 (o + 0x14); m.susE = w24 (o + 0x18); m.relS = w24 (o + 0x1c); m.loopStartW = m.susS; m.loopEndW = m.susE; m.startW = w24 (o + 0x10); m.relE = w24 (o + 0x20);
        m.lpTune = (int) (int8_t) o[0x26]; m.rlTune = (int) (int8_t) o[0x27];                          // sustain / release loop tune (Table 5)
        const int blk0 = u16 (&t.cat[(size_t) s * 0x20 + 0x1c]), nb = u16 (&t.cat[(size_t) s * 0x20 + 0x1e]);
        if (nb > 0) m.blocks = nb;
        if (waves && m.words > 0)
        {
            m.pcm.assign ((size_t) m.words, 0);
            std::vector<uint8_t> b ((size_t) m.words * 2);
            if (read (kWave + (uint64_t) blk0 * kBlockB, b.size(), b.data()))
            {
                for (long i = 0; i < m.words; ++i) m.pcm[(size_t) i] = (int16_t) (b[(size_t) (2 * i)] | (b[(size_t) (2 * i + 1)] << 8));
                m.haveBlocks = m.blocks; m.complete = true;
            }
        }
        out.usedSec += m.sec;
        m.raw.assign (o, o + 0x30);
        out.samples.push_back (std::move (m));
    }
    // partials (same record as on the floppy)
    for (int x : parts)
    {
        const uint8_t* o = &t.part[(size_t) x * 0x80];
        auto sb = [&] (size_t i) { return (int) (int8_t) o[i]; };
        DiskVolume::Partial pt;
        for (int k = 0; k < 4; ++k)
        {
            const size_t q = 0x10 + (size_t) k * 0x10;
            const int si = u16 (o + q); const auto it = sm.find (si);
            pt.smp[k] = si != 0xffff && it != sm.end() ? it->second : -1;
            pt.velLo[k] = std::max (1, (int) o[q + 7]); pt.velHi[k] = std::min (127, std::max (1, (int) o[q + 9]));
            pt.kf[k] = sb (q + 2); pt.fadeL[k] = o[q + 8] & 0x7f; pt.fadeH[k] = o[q + 10] & 0x7f;
            pt.slotLevel[k] = o[q + 3] & 0x7f; pt.slotPan[k] = sb (q + 4); pt.tune[k] = sb (q + 5) * 100 + sb (q + 6);
        }
        pt.level = o[0x1e] & 0x7f;
        pt.outA = (int) (int8_t) o[0x1c]; pt.pan = sb (0x2c); pt.coarse = sb (0x2d); pt.fine = sb (0x2e); pt.smtVel = o[0x2f] & 1;   // Partial Common (MIDI Implementation Table 4)
        pt.lfoKF = sb (0x74); pt.lfoDetune = o[0x75] & 0x7f;
        for (int k = 0; k < 16; ++k) { const char ch = (char) o[k]; pt.name += (ch >= 32 && ch < 127) ? ch : ' '; }
        pt.tvfCurve = 1 + (o[0x4e] & 3); pt.tvfCurveSens = sb (0x4f); pt.tvfTimeVel = sb (0x50); pt.tvfKfPt = o[0x5c] & 0x7f;
        pt.tvfPitch = sb (0x5b); pt.tvfKeyF = sb (0x5d); pt.tvfCutKF = sb (0x5f); pt.tvfRVel = sb (0x7a);       // MIDI Implementation Table 4 (15.12.): 0x5b ENV Pitch Depth, 0x5d ENV Time KF, 0x5e ENV Depth KF, 0x5f TVF Cutoff KF, 0x7a TVF Release Velocity Sens
        pt.tvaCurve = 1 + (o[0x60] & 3); pt.tvaCurveSens = sb (0x61); pt.tvaTimeVel = sb (0x62); pt.tvaKfPt = o[0x6c] & 0x7f;
        pt.tvaKeyF = sb (0x6d); pt.tvaLevelKF = sb (0x6f); pt.tvaRVel = sb (0x7b);                              // Table 4: 0x6b / 0x6e dummy, 0x6d TVA ENV Time KF, 0x6f TVA Level KF, 0x7b TVA Release Velocity Sens
        pt.tvfMode = sb (0x4b); pt.tvfCut = o[0x4c] & 0x7f; pt.tvfRes = o[0x4d] & 0x7f; pt.tvfVel = sb (0x51); pt.tvfDepth = sb (0x5a);
        for (int k = 0; k < 4; ++k) { pt.tvfL[k] = o[0x52 + k] & 0x7f; pt.tvfT[k] = o[0x56 + k] & 0x7f; }
        pt.lfoWave = o[0x70] & 7; pt.lfoRate = o[0x71] & 0x7f; pt.lfoSync = o[0x72] & 1; pt.lfoDelay = o[0x73] & 0x7f;
        pt.lfoPitch = sb (0x76); pt.lfoTvf = sb (0x77); pt.lfoTva = sb (0x78);
        for (int k = 0; k < 4; ++k) { pt.tvaL[k] = o[0x63 + k] & 0x7f; pt.tvaT[k] = o[0x67 + k] & 0x7f; }
        pt.raw.assign (o, o + 0x80);
        out.partials.push_back (pt);
    }
    // patches (floppy record + u16 key map at +0x100)
    for (int pa : patches)
    {
        const uint8_t* po = &t.patch[(size_t) pa * 0x200];
        out.patchNames.push_back (str16 (po)); out.patchPc.push_back (po[0x10] & 0x7f);
        std::array<int16_t, 88> km;
        for (int k = 0; k < 88; ++k) { const int x = u16 (po + 0x100 + 2 * k); const auto it = am.find (x); km[(size_t) k] = x != 0xffff && it != am.end() ? (int16_t) it->second : (int16_t) -1; }
        out.patchKey.push_back (km);
        DiskVolume::PatchInfo pi;
        pi.pan = (int8_t) po[0x12]; pi.level = po[0x13] & 0x7f; pi.octave = (int8_t) po[0x18];
        pi.coarse = (int8_t) po[0x19]; pi.fine = (int8_t) po[0x1a]; pi.tune = pi.coarse * 100 + pi.fine; pi.cutoff = (int8_t) po[0x16];
        pi.outA = std::min (12, (int) (po[0x1f] & 0x7f)); pi.prio = po[0x15] & 1; pi.analog = po[0x1e] & 0x7f; pi.oneShot = po[0xfd] & 1;
        pi.smtSel = std::max (-1, std::min (3, (int) (int8_t) po[0x1b])); pi.smtSens = (int8_t) po[0x1c]; pi.ctrlSel = po[0xf0] & 0x7f; pi.bendUp = po[0xe0] & 0x7f; pi.bendDown = po[0xe1] & 0x7f;
        for (int r = 0; r < 8; ++r) for (int c = 0; c < 4; ++c) if (DiskVolume::kCtlOff[r][c]) pi.ctl[r][c] = (int8_t) po[DiskVolume::kCtlOff[r][c]];
        pi.reso = (int8_t) po[0xef]; pi.attack = (int8_t) po[0xf8]; pi.release = (int8_t) po[0xf9]; pi.vsens = (int8_t) po[0x17];
        for (int k = 0; k < 88; ++k) pi.type[k] = po[0x80 + k];
        pi.raw.assign (po, po + 0x100);
        out.patchInfo.push_back (pi);
    }
    // performances (floppy record + u16 patch per part at +0x100)
    for (int p : perfs)
    {
        const uint8_t* o = &t.perf[(size_t) p * 0x200];
        out.perfNames.push_back (str16 (o));
        DiskVolume::PerfMap m;
        for (int q = 0; q < 16; ++q)
        {
            const int pa = u16 (o + 0x100 + 2 * q); const auto it = tm.find (pa);
            m.patch[q] = pa != 0xffff && it != tm.end() ? it->second : -1;
            m.chan[q] = (o[0x40 + q] & 0x80) ? ((q & 1) ? o[0x30 + q / 2] >> 4 : o[0x30 + q / 2] & 15) + 1 : 0;     // level bit 7 = MIDI ch On (Table 2)
            m.level[q] = o[0x40 + q] & 0x7f;
        }
        m.raw.assign (o, o + 0x100);
        out.perfMaps.push_back (m);
    }
    out.nPerf = (int) out.perfNames.size(); out.nPatch = (int) out.patchNames.size(); out.nPartial = (int) out.partials.size(); out.nSample = (int) out.samples.size();
    if (! out.perfMaps.empty())
    {
        out.hasMap = true;
        for (int q = 0; q < 16; ++q) { out.partPatch[q] = out.perfMaps[0].patch[q]; out.partChan[q] = out.perfMaps[0].chan[q]; out.partLevel[q] = out.perfMaps[0].level[q]; }
    }
    return true;
}

const std::vector<std::pair<std::string, double>>& RolandHd::items (int tg) const
{
    tg = std::max (0, std::min (7, tg));
    if (itemCached[tg]) return itemCache[tg];
    auto& out = itemCache[tg]; out.clear(); itemCached[tg] = true;
    const auto& t = tab;
    std::vector<double> ssec ((size_t) std::max (0, nSample), 0.0);
    for (int i = 0; i < nSample; ++i) { const uint8_t* o = &t.smp[(size_t) i * 0x30]; ssec[(size_t) i] = (w24 (o + 0x20) > w24 (o + 0x10) ? (double) (w24 (o + 0x20) - w24 (o + 0x10)) : 0.0) / rateOf (o[0x2c] & 15); }
    const int n = tg == 0 ? 0 : tg == 1 || tg == 7 ? nPerf : tg == 2 || tg == 6 ? nPatch : tg == 3 || tg == 5 ? nPartial : nSample;
    std::vector<int> mark ((size_t) std::max (0, nSample), -1);
    for (int i = 0; i < n; ++i)
    {
        const uint8_t* rec = tg == 1 || tg == 7 ? &t.perf[(size_t) i * 0x200] : tg == 2 || tg == 6 ? &t.patch[(size_t) i * 0x200] : tg == 3 || tg == 5 ? &t.part[(size_t) i * 0x80] : &t.smp[(size_t) i * 0x30];
        double sec = 0;
        if (tg <= 4)
        {
            std::vector<int> pats, parts, smps;
            auto addS = [&] (int s) { if (s >= 0 && s < nSample && mark[(size_t) s] != i) { mark[(size_t) s] = i; sec += ssec[(size_t) s]; } };
            auto addP = [&] (int x) { if (x < 0 || x >= nPartial) return; for (int k = 0; k < 4; ++k) { const int s = u16 (&t.part[(size_t) x * 0x80 + 0x10 + 0x10 * k]); if (s != 0xffff) addS (s); } };
            auto addPa = [&] (int pa) { if (pa < 0 || pa >= nPatch) return; for (int k = 0; k < 88; ++k) { const int x = u16 (&t.patch[(size_t) pa * 0x200 + 0x100 + 2 * k]); if (x != 0xffff) addP (x); } };
            if (tg == 4) addS (i); else if (tg == 3) addP (i); else if (tg == 2) addPa (i);
            else for (int q = 0; q < 16; ++q) { const int pa = u16 (&t.perf[(size_t) i * 0x200 + 0x100 + 2 * q]); if (pa != 0xffff) addPa (pa); }
        }
        out.push_back ({ str16 (rec), sec });
    }
    return out;
}

// ---------------------------------------------------------------------------------------------
// Disk Save to the hard disk (18.12.). Model measured on a real S-760 (Docs/HD_Schreibformat.md): saving L701 onto the
// empty HD10 gives byte for byte the image of the S-760 (test Tools/os_vergleich/hd_save_test.cpp), appending a patch
// to that disk: all bytes the OS manages as measured (one byte of an earlier cancelled save excepted).
namespace
{
constexpr uint64_t kFat = 0x80800, kPartX = 0x2b1000 + 59 * 9216;          // FAT (u16 per wave block), partial extension table (0x80 per partial)
constexpr uint64_t kCatBase[5] = { 0xa0800, 0xa1800, 0xa5800, 0xad800, 0xcd800 };
constexpr int kCatMax[5] = { 128, 512, 1024, 4096, 7808 };
constexpr int kRecSize[5] = { 0x100, 0x200, 0x200, 0x80, 0x30 };
constexpr uint64_t kRecBase[5] = { 0x10d800, 0x115800, 0x155800, 0x1d5800, 0x255800 };
inline void p16 (uint8_t* p, int v) { p[0] = (uint8_t) v; p[1] = (uint8_t) (v >> 8); }
}

bool RolandHd::save (const DiskVolume& v, const SaveReq& rq, const Writer& wr, SaveResult& res) const
{
    res = SaveResult();
    if (! read || (! wr && rq.sameName >= 0)) { res.error = "Can't Execute"; return false; }     // only counting the same names needs no writer
    // ---- what is saved (Basic Operation p.8-9): named, used by the level above, not 0 seconds
    const int nPf = (int) v.perfMaps.size(), nPa = (int) v.patchKey.size(), nPt = (int) v.partials.size(), nSm = (int) v.samples.size();
    std::vector<char> usePf ((size_t) nPf, 0), usePa ((size_t) nPa, 0), usePt ((size_t) nPt, 0), useSm ((size_t) nSm, 0);
    auto named = [] (const std::string& n) { for (char c : n) if (c != ' ') return true; return false; };
    auto smpOk = [&] (int s) { return s >= 0 && s < nSm && ! v.samples[(size_t) s].pcm.empty() && named (v.samples[(size_t) s].name); };
    const int tg = rq.target;
    if (tg == 0) for (int i = 0; i < nPf; ++i) usePf[(size_t) i] = i < (int) v.perfNames.size() && named (v.perfNames[(size_t) i]);
    for (int i : rq.items)
    {
        if (tg == 1 && i >= 0 && i < nPf) usePf[(size_t) i] = 1;
        if (tg == 2 && i >= 0 && i < nPa) usePa[(size_t) i] = 1;
        if (tg == 3 && i >= 0 && i < nPt) usePt[(size_t) i] = 1;
        if (tg == 4 && smpOk (i)) useSm[(size_t) i] = 1;
    }
    for (int f = 0; f < nPf; ++f) if (usePf[(size_t) f]) for (int q = 0; q < 16; ++q) { const int p = v.perfMaps[(size_t) f].patch[q]; if (p >= 0 && p < nPa) usePa[(size_t) p] = 1; }
    for (int p = 0; p < nPa; ++p) if (usePa[(size_t) p]) for (int k = 0; k < 88; ++k) { const int x = v.patchKey[(size_t) p][(size_t) k]; if (x >= 0 && x < nPt) usePt[(size_t) x] = 1; }
    for (int x = 0; x < nPt; ++x) if (usePt[(size_t) x]) for (int k = 0; k < 4; ++k) if (smpOk (v.partials[(size_t) x].smp[k])) useSm[(size_t) v.partials[(size_t) x].smp[k]] = 1;
    const auto rec = buildRecords (v);
    auto recOf = [&] (int type, int i) -> const uint8_t* {
        if (type == 1) return &rec[0x4e00 + (size_t) i * 0x100]; if (type == 2) return &rec[0x8e00 + (size_t) i * 0x100];
        if (type == 3) return &rec[0x10e00 + (size_t) i * 0x80]; return &rec[0x18e00 + (size_t) (i / 10) * 0x200 + (size_t) (i % 10) * 0x30]; };
    auto catName = [&] (const uint8_t* r16) { std::string n ((const char*) r16, 16); if (! rq.id.empty()) for (size_t k = 0; k < 3 && k < rq.id.size(); ++k) n[k] = rq.id[k]; return n; };
    // ---- the disk as it is
    uint8_t h[0x200]; if (! read (0, sizeof h, h)) { res.error = "HD Read Error"; return false; }
    int cnt[5]; for (int t = 0; t < 5; ++t) cnt[t] = u16 (h + 0x114 + 2 * t);
    std::vector<uint8_t> fatB (0x20000); if (! read (kFat, fatB.size(), fatB.data())) { res.error = "HD Read Error"; return false; }
    std::vector<uint16_t> fat (0x10000); for (size_t i = 0; i < fat.size(); ++i) fat[i] = (uint16_t) u16 (&fatB[2 * i]);
    std::vector<uint8_t> cat[5];
    for (int t = 0; t < 5; ++t) { cat[t].assign ((size_t) kCatMax[t] * 0x20, 0); if (cnt[t] > 0 && ! read (kCatBase[t], (size_t) std::min (cnt[t], kCatMax[t]) * 0x20, cat[t].data())) { res.error = "HD Read Error"; return false; } }
    auto findName = [&] (int t, const std::string& n) { for (int i = 0; i < std::min (cnt[t], kCatMax[t]); ++i) if (std::memcmp (&cat[t][(size_t) i * 0x20], n.data(), 16) == 0 && cat[t][(size_t) i * 0x20 + 0x10] == 0x40 + t) return i; return -1; };
    // ---- same names (Basic Operation p.8-12)
    std::vector<std::string> nm[5];
    std::vector<int> list[5];                                                   // memory index of what is saved, per type
    for (int i = 0; i < nSm; ++i) if (useSm[(size_t) i]) list[4].push_back (i);
    for (int i = 0; i < nPt; ++i) if (usePt[(size_t) i]) list[3].push_back (i);
    for (int i = 0; i < nPa; ++i) if (usePa[(size_t) i]) list[2].push_back (i);
    for (int i = 0; i < nPf; ++i) if (usePf[(size_t) i]) list[1].push_back (i);
    if (tg == 0) list[0].push_back (0);
    std::string volName ((size_t) 16, ' '); { const std::string n = v.id + ":" + v.name; for (size_t k = 0; k < 16 && k < n.size(); ++k) volName[k] = n[k]; }
    for (int t = 0; t < 5; ++t) for (int i : list[t]) nm[t].push_back (t == 0 ? catName ((const uint8_t*) volName.data()) : catName (recOf (t, i)));
    for (int t = 0; t < 5; ++t) for (const auto& n : nm[t]) if (findName (t, n) >= 0) ++res.same[t];
    if (rq.sameName < 0) { res.asked = true; return true; }                     // only count (for "Same Name Found")
    // ---- disk numbers
    std::vector<int> g[5]; std::vector<char> write[5];
    int add[5] = {};
    for (int t = 0; t < 5; ++t)
        for (size_t k = 0; k < list[t].size(); ++k)
        {
            const int ex = findName (t, nm[t][k]);
            if (ex >= 0) { g[t].push_back (ex); write[t].push_back (rq.sameName == 0); }      // 0: overwrite (the same disk number, GUESS), 1: keep the one on the disk
            else { g[t].push_back (cnt[t] + add[t]++); write[t].push_back (1); }
        }
    for (int t = 0; t < 5; ++t) if (cnt[t] + add[t] > kCatMax[t]) { res.error = "Directory Full"; return false; }
    std::map<int, int> gS, gP, gT, gF;
    for (size_t k = 0; k < list[4].size(); ++k) gS[list[4][k]] = g[4][k];
    for (size_t k = 0; k < list[3].size(); ++k) gP[list[3][k]] = g[3][k];
    for (size_t k = 0; k < list[2].size(); ++k) gT[list[2][k]] = g[2][k];
    for (size_t k = 0; k < list[1].size(); ++k) gF[list[1][k]] = g[1][k];
    // ---- wave blocks: free the old chain of an overwritten sample, chains from the first free block
    std::vector<int> first (list[4].size(), 0), nbs (list[4].size(), 0);
    long need = 0;
    for (size_t k = 0; k < list[4].size(); ++k) if (write[4][k]) need += (long) ((v.samples[(size_t) list[4][k]].pcm.size() + kBlockWords - 1) / kBlockWords);
    for (size_t k = 0; k < list[4].size(); ++k)
        if (write[4][k] && g[4][k] < cnt[4])
        {
            int b = u16 (&cat[4][(size_t) g[4][k] * 0x20 + 0x1c]); int guard = 0;
            const int nOld = u16 (&cat[4][(size_t) g[4][k] * 0x20 + 0x1e]);
            while (nOld > 0 && b >= 2 && b < 0xfff0 && guard++ < 0x10000) { const int nx = fat[(size_t) b]; fat[(size_t) b] = 0; fat[1] = (uint16_t) (fat[1] + 1); b = nx; }
        }
    if (need > (long) fat[1]) { res.error = "Disk Memory Full"; return false; }   // GUESS: nothing is written (the S-760 saves a part)
    size_t nxt = 2;
    std::vector<std::pair<uint64_t, std::vector<uint8_t>>> out;                  // (offset, bytes) in the order they are written: waves, records, catalog, FAT, header
    for (size_t k = 0; k < list[4].size(); ++k)
    {
        const int s = list[4][k];
        nbs[k] = (int) ((v.samples[(size_t) s].pcm.size() + kBlockWords - 1) / kBlockWords);
        if (! write[4][k]) { first[k] = u16 (&cat[4][(size_t) g[4][k] * 0x20 + 0x1c]); nbs[k] = u16 (&cat[4][(size_t) g[4][k] * 0x20 + 0x1e]); continue; }
        std::vector<size_t> ch;
        while ((int) ch.size() < nbs[k] && nxt < fat.size()) { if (fat[nxt] == 0) ch.push_back (nxt); ++nxt; }
        for (size_t i = 0; i < ch.size(); ++i) fat[ch[i]] = (uint16_t) (i + 1 < ch.size() ? ch[i + 1] : 0xfff8);
        fat[1] = (uint16_t) (fat[1] - ch.size());
        first[k] = ch.empty() ? 0 : (int) ch[0];
        const auto words = sampleBlocks (v, s);
        for (size_t i = 0; i < ch.size(); ++i)
        {
            std::vector<uint8_t> b (kBlockB);
            for (size_t j = 0; j < (size_t) kBlockWords; ++j) { const int16_t x = words[i * (size_t) kBlockWords + j]; b[2 * j] = (uint8_t) x; b[2 * j + 1] = (uint8_t) ((uint16_t) x >> 8); }
            out.push_back ({ kWave + (uint64_t) ch[i] * kBlockB, std::move (b) });
        }
    }
    // ---- records
    auto blocksOfSmp = [&] (const std::vector<int>& smps) { std::map<int, int> u; for (int s : smps) { const auto it = gS.find (s); if (it != gS.end()) for (size_t k = 0; k < list[4].size(); ++k) if (list[4][k] == s) u[it->second] = nbs[k]; } long n = 0; for (auto& x : u) n += x.second; return (int) n; };
    auto smpsOfPart = [&] (int x) { std::vector<int> r; for (int k = 0; k < 4; ++k) if (gS.count (v.partials[(size_t) x].smp[k])) r.push_back (v.partials[(size_t) x].smp[k]); return r; };
    auto smpsOfPatch = [&] (int p) { std::vector<int> r; for (int k = 0; k < 88; ++k) { const int x = v.patchKey[(size_t) p][(size_t) k]; if (x >= 0 && gP.count (x)) for (int s : smpsOfPart (x)) r.push_back (s); } return r; };
    auto smpsOfPerf = [&] (int f) { std::vector<int> r; for (int q = 0; q < 16; ++q) { const int p = v.perfMaps[(size_t) f].patch[q]; if (p >= 0 && gT.count (p)) for (int s : smpsOfPatch (p)) r.push_back (s); } return r; };
    std::vector<int> catBlocks[5];
    for (size_t k = 0; k < list[4].size(); ++k)
    {
        catBlocks[4].push_back (nbs[k]);
        if (! write[4][k]) continue;
        std::vector<uint8_t> r (recOf (4, list[4][k]), recOf (4, list[4][k]) + 0x30);
        r[0x28] = 0; r[0x29] = 0; r[0x2c] &= (uint8_t) ~0x10;                    // floppy position / flag are not kept on the hard disk
        out.push_back ({ kRecBase[4] + (uint64_t) g[4][k] * 0x30, std::move (r) });
    }
    for (size_t k = 0; k < list[3].size(); ++k)
    {
        const int x = list[3][k];
        catBlocks[3].push_back (blocksOfSmp (smpsOfPart (x)));
        if (! write[3][k]) continue;
        std::vector<uint8_t> r (recOf (3, x), recOf (3, x) + 0x80);
        for (int j = 0; j < 4; ++j) { const int s = v.partials[(size_t) x].smp[j]; const auto it = gS.find (s); p16 (&r[0x10 + (size_t) j * 0x10], it != gS.end() ? it->second : 0xffff); }
        out.push_back ({ kRecBase[3] + (uint64_t) g[3][k] * 0x80, std::move (r) });
        out.push_back ({ kPartX + (uint64_t) g[3][k] * 0x80, std::vector<uint8_t> (0x80, 0) });    // partial extension table: 0 (measured)
    }
    for (size_t k = 0; k < list[2].size(); ++k)
    {
        const int p = list[2][k];
        catBlocks[2].push_back (blocksOfSmp (smpsOfPatch (p)));
        if (! write[2][k]) continue;
        std::vector<uint8_t> r (recOf (2, p), recOf (2, p) + 0x100); r.resize (0x200, 0xff);
        for (int j = 0; j < 88; ++j) { const int x = v.patchKey[(size_t) p][(size_t) j]; const auto it = gP.find (x); p16 (&r[0x100 + (size_t) j * 2], x >= 0 && it != gP.end() ? it->second : 0xffff); }
        out.push_back ({ kRecBase[2] + (uint64_t) g[2][k] * 0x200, std::move (r) });
    }
    for (size_t k = 0; k < list[1].size(); ++k)
    {
        const int f = list[1][k];
        catBlocks[1].push_back (blocksOfSmp (smpsOfPerf (f)));
        if (! write[1][k]) continue;
        std::vector<uint8_t> r (recOf (1, f), recOf (1, f) + 0x100); r.resize (0x200, 0);
        for (int q = 0; q < 16; ++q) { const int p = v.perfMaps[(size_t) f].patch[q]; const auto it = gT.find (p); p16 (&r[0x100 + (size_t) q * 2], p >= 0 && it != gT.end() ? it->second : 0xffff); }
        std::fill (r.begin() + 0x120, r.begin() + 0x17f, (uint8_t) 0xff); std::fill (r.begin() + 0x1e0, r.begin() + 0x1e4, (uint8_t) 0xff);   // measured, meaning unknown
        out.push_back ({ kRecBase[1] + (uint64_t) g[1][k] * 0x200, std::move (r) });
    }
    if (tg == 0)
    {
        std::vector<int> all; for (int f : list[1]) for (int s : smpsOfPerf (f)) all.push_back (s);
        catBlocks[0].push_back (blocksOfSmp (all));
        if (write[0][0])
        {
            std::vector<uint8_t> r (0x100, 0xff);
            std::memcpy (r.data(), volName.data(), 16); std::fill (r.begin() + 16, r.begin() + 32, (uint8_t) 0);
            size_t j = 0x20; for (int gf : g[1]) if (j + 2 <= 0x100) { p16 (&r[j], gf); j += 2; }
            out.push_back ({ kRecBase[0] + (uint64_t) g[0][0] * 0x100, std::move (r) });
        }
    }
    // ---- catalog: 32 bytes, doubly linked in the order of the disk numbers
    for (int t = 0; t < 5; ++t)
    {
        const int n = cnt[t] + add[t];
        for (size_t k = 0; k < list[t].size(); ++k)
        {
            if (! write[t][k]) continue;
            const int i = g[t][k];
            uint8_t e[32] = {};
            std::memcpy (e, nm[t][k].data(), 16); e[0x10] = (uint8_t) (0x40 + t); e[0x11] = 0;
            if (i < cnt[t]) std::memcpy (e + 0x12, &cat[t][(size_t) i * 0x20 + 0x12], 4);                 // overwritten in place: links stay
            else { p16 (e + 0x12, i + 1 < n ? 0x8000 | (i + 1) : 0xffff); p16 (e + 0x14, i > 0 ? 0x8000 | (i - 1) : 0xffff); }
            p16 (e + 0x16, i);
            p16 (e + 0x1c, t == 4 ? first[k] : 0); p16 (e + 0x1e, catBlocks[t][k]);
            out.push_back ({ kCatBase[t] + (uint64_t) i * 0x20, std::vector<uint8_t> (e, e + 32) });
        }
        if (add[t] > 0 && cnt[t] > 0)                                            // the entry that was last links to the first new one
        {
            uint8_t e[32]; std::memcpy (e, &cat[t][(size_t) (cnt[t] - 1) * 0x20], 32); p16 (e + 0x12, 0x8000 | cnt[t]);
            out.push_back ({ kCatBase[t] + (uint64_t) (cnt[t] - 1) * 0x20, std::vector<uint8_t> (e, e + 32) });
        }
    }
    { std::vector<uint8_t> b (0x20000); for (size_t i = 0; i < fat.size(); ++i) p16 (&b[2 * i], fat[i]); out.push_back ({ kFat, std::move (b) }); }
    { std::vector<uint8_t> b (10); for (int t = 0; t < 5; ++t) p16 (&b[(size_t) t * 2], cnt[t] + add[t]); out.push_back ({ 0x114, std::move (b) }); }
    std::vector<std::pair<uint64_t, std::vector<uint8_t>>> merged;              // contiguous pieces in one write (the host opens the file for every write)
    for (auto& o : out)
    {
        if (! merged.empty() && merged.back().first + merged.back().second.size() == o.first && merged.back().second.size() < (8u << 20)) merged.back().second.insert (merged.back().second.end(), o.second.begin(), o.second.end());
        else merged.push_back (std::move (o));
    }
    for (const auto& o : merged) if (! wr (o.first, o.second.data(), o.second.size())) { res.error = "HD Write Error"; return false; }
    for (int t = 0; t < 5; ++t) for (size_t k = 0; k < list[t].size(); ++k) if (write[t][k]) { res.names[t].push_back (nm[t][k]); ++res.written[t]; }
    res.freeBlocks = fat[1];
    return true;
}

std::vector<uint8_t> RolandHd::blankHead (uint64_t fileBytes, const std::string& name)
{
    const uint32_t kData = 0x2B1000, kBlk = 9216;
    std::vector<uint8_t> b (0x3B6000, 0);
    static const uint8_t kHead[0x60] = { 0x00, 0x00, 0x00, 0x00, 0x53, 0x37, 0x37, 0x30, 0x20, 0x4d, 0x52, 0x32, 0x35, 0x41, 0x00, 0x40, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x00, 0x20, 0x53, 0x2d, 0x37, 0x36, 0x30, 0x20, 0x53, 0x79, 0x73, 0x74, 0x65, 0x6d, 0x20, 0x44, 0x69, 0x73, 0x6b, 0x20, 0x20, 0x20, 0x20, 0x56, 0x65, 0x72, 0x2e, 0x20, 0x32, 0x2e, 0x32, 0x34, 0x00, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x43, 0x6f, 0x70, 0x79, 0x72, 0x69, 0x67, 0x68, 0x74, 0x20, 0x20, 0x20, 0x52, 0x6f, 0x6c, 0x61, 0x6e, 0x64, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x00 };   // bytes 0x00 - 0x5F of the measured image ("S770 MR25A", system text)
    std::memcpy (b.data(), kHead, 0x60);
    std::memset (&b[0x60], 0xff, 0xa0);
    std::string nm = "ID0:" + name; nm.resize (16, ' ');
    std::memcpy (&b[0x100], nm.data(), 16);
    const uint64_t room = fileBytes > kData ? (fileBytes - kData) / kBlk : 0;
    const uint32_t blocks = (uint32_t) std::min<uint64_t> (65526, room);
    const uint32_t sectors = (kData + blocks * kBlk) / 512;
    for (int i = 0; i < 4; ++i) b[0x110 + (size_t) i] = (uint8_t) (sectors >> (8 * i));
    std::memset (&b[0x11e], 0xff, 0x400 - 0x11e);
    auto fat = [&] (uint32_t i, uint16_t v) { b[0x80800 + 2 * i] = (uint8_t) v; b[0x80800 + 2 * i + 1] = (uint8_t) (v >> 8); };
    for (uint32_t i = 0; i < 65536; ++i)
        fat (i, i == 0 ? 0xfffa : i == 1 ? (uint16_t) (blocks > 116 ? blocks - 116 : 0) : i <= 58 ? 0xfffe : i <= 115 ? 0xfffd : i == 65534 ? 0xfffe : i < blocks ? 0 : 0xffff);
    std::memset (&b[0x10D800], 0xff, 0x2B5800 - 0x10D800);       // records + blocks 0, 1
    std::memset (&b[0x335C00], 0xff, 0x3B5C00 - 0x335C00);       // reserved blocks 59 ff. (partial extension table), last 1 KB 0 as measured
    return b;
}
}
