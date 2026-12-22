#include "S760Disk.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace s760
{
namespace
{
std::string trimRight (std::string s)
{
    while (! s.empty() && (s.back() == ' ' || s.back() == 0)) s.pop_back();
    return s;
}

bool validName (const uint8_t* p)          // "ID :Name" - printable, ':' as fourth character
{
    if (p[3] != ':') return false;
    for (int i = 0; i < 16; ++i) if (p[i] != 0 && (p[i] < 32 || p[i] > 126)) return false;
    return p[0] > 32;
}

std::string nameAt (const std::vector<uint8_t>& d, size_t o)
{
    std::string s ((const char*) &d[o], 16);
    return trimRight (s);
}

int u16le (const std::vector<uint8_t>& d, size_t o) { return d[o] | (d[o + 1] << 8); }

// how periodic a stretch of wave data is: best normalised autocorrelation over lags 16..400 (used to find the real start of each sample)
double periodicity (const std::vector<int16_t>& v, size_t from, size_t n, double* bestLag = nullptr, size_t lagLimit = 400, size_t maxWin = 2048)
{
    if (n > maxWin) { from += (n - maxWin) / 2; n = maxWin; }
    if (n < 64 || from + n > v.size()) return 0;
    double mean = 0; for (size_t i = 0; i < n; ++i) mean += v[from + i]; mean /= (double) n;
    double e0 = 0; for (size_t i = 0; i < n; ++i) { const double x = v[from + i] - mean; e0 += x * x; }
    if (e0 < 1.0) return 0;
    double best = 0; int bl = 0;
    const size_t maxLag = std::min<size_t> (lagLimit, n / 2);
    std::vector<double> rs (maxLag + 1, 0.0);
    for (size_t lag = 16; lag <= maxLag; ++lag)
    {
        double c = 0, e1 = 0;
        for (size_t i = 0; i + lag < n; i += 2) { const double a = v[from + i] - mean, b = v[from + i + lag] - mean; c += a * b; e1 += b * b; }
        double e00 = 0; for (size_t i = 0; i + lag < n; i += 2) { const double a = v[from + i] - mean; e00 += a * a; }
        const double r = c / std::sqrt (e00 * e1 + 1e-9);
        rs[lag] = r; if (r > best) best = r;
    }
    for (size_t lag = 16; lag <= maxLag && bl == 0; ++lag)                      // fundamental = shortest lag that is (nearly) as good as the best one
        if (rs[lag] >= 0.93 * best && (lag + 1 > maxLag || rs[lag] >= rs[lag + 1]) && rs[lag] >= rs[lag - 1]) bl = (int) lag;
    if (bestLag) *bestLag = bl;
    return best;
}

}   // anonymous namespace

// Wave memory of the S-760 / S-770: 4608 words (16 bit, 9216 bytes) per block.  The sample records lie one after the other (start block = sum of the block
// counts of the samples before).  A disk holds 146 consecutive blocks from disk offset 0x1f800 on; a set of several disks continues with the next 146 blocks
// (byte 0x100 of the disk = its number, 0 based).  Fill 0x0f0f marks unused memory.  (Measured on the Roland library L-701 .. L-711.)
constexpr size_t kWaveBase = 0x1f800, kBlockBytes = 9216;
constexpr int kBlocksPerDisk = 146;

static void fillPcm (DiskVolume& v)
{
    for (auto& sm : v.samples)
    {
        sm.pcm.assign ((size_t) std::max (0L, sm.words), 0);
        sm.haveBlocks = 0;
        const int nb = (int) ((sm.words + kBlockWords - 1) / kBlockWords);
        for (int k = 0; k < nb; ++k)
        {
            const int blk = sm.startBlock + k;
            if (blk < 0 || blk >= (int) v.have.size() || ! v.have[(size_t) blk]) continue;
            ++sm.haveBlocks;
            const size_t from = (size_t) k * kBlockWords, to = std::min (sm.pcm.size(), from + kBlockWords);
            for (size_t i = from; i < to; ++i) sm.pcm[i] = v.mem[(size_t) blk * kBlockWords + (i - from)];
        }
        sm.complete = sm.haveBlocks >= nb;
    }
}

static void takeDisk (DiskVolume& v, const std::vector<uint8_t>& d)
{   // each sample record says where its blocks are: +0x28 first block on the disk, +0x29 disk of the set (item 59, measured on L701 .. L707):
    // disks of a S-760 (Ver. 2.14) start at block 5, a sample that runs over the end of a disk goes on at block 0 of the next disk
    if (d.size() < kWaveBase + kBlockBytes) return;
    const int idx = d[0x100], per = std::max (1, v.perDisk);               // 720 KB disks hold 66 blocks, 1.44 MB disks 146 (item 69)
    for (const auto& sm : v.samples)
    {
        const int db = sm.raw.size() >= 0x30 ? sm.raw[0x28] : sm.startBlock % per, dn = sm.raw.size() >= 0x30 ? sm.raw[0x29] : sm.startBlock / per;
        for (int k = 0; k < sm.blocks; ++k)
        {
            const int p = db + k, disk = dn + p / per, onDisk = p % per, blk = sm.startBlock + k;
            if (kWaveBase + (size_t) (onDisk + 1) * kBlockBytes > d.size()) continue;
            if (disk != idx || blk >= (int) v.have.size()) continue;
            const size_t o = kWaveBase + (size_t) onDisk * kBlockBytes;
            bool fill = true;
            for (size_t i = 0; i < kBlockWords && fill; ++i) if (d[o + 2 * i] != 0x0f || d[o + 2 * i + 1] != 0x0f) fill = false;
            if (fill) continue;
            for (size_t i = 0; i < kBlockWords; ++i) v.mem[(size_t) blk * kBlockWords + i] = (int16_t) (d[o + 2 * i] | (d[o + 2 * i + 1] << 8));
            v.have[(size_t) blk] = 1;
        }
    }
}

static void loadWaves (const std::vector<uint8_t>& d, DiskVolume& v)
{
    int total = 0;
    for (auto& sm : v.samples) { sm.startBlock = total; total += sm.blocks; }
    v.mem.assign ((size_t) total * kBlockWords, 0);
    v.have.assign ((size_t) total, 0);
    v.diskNo = d.size() > 0x100 ? d[0x100] : 0; v.multiDisk = d.size() > 0x101 && d[0x101] != 0;
    v.setDisks = d.size() > 0x101 ? d[0x101] + 1 : 1;                   // byte 0x101 = last disk of the set (1 for 2 disks, 3 for the 4-disk D-50 bank; item 69)
    v.perDisk = d.size() > kWaveBase ? std::max (1, std::min (kBlocksPerDisk, (int) ((d.size() - kWaveBase) / kBlockBytes))) : kBlocksPerDisk;
    takeDisk (v, d);
    fillPcm (v);
}

bool mergeDisk (DiskVolume& v, const std::vector<uint8_t>& d)
{
    if (d.size() < kWaveBase + kBlockBytes || d[4] != 'S' || d[5] != '7' || d[0x100] == v.diskNo) return false;      // 720 KB and 1.44 MB disks (item 69)
    takeDisk (v, d);
    fillPcm (v);
    return true;
}

bool parseFloppy (const std::string& fileName, std::vector<uint8_t> bytes, Floppy& out)
{
    out = Floppy();
    out.fileName = fileName;
    if (bytes.size() < 0x19000 + 0x30) { out.error = "Not a sound disk (too small)"; return false; }
    if (bytes[4] != 'S' || bytes[5] != '7' || (bytes[6] != '7' && bytes[6] != '6') || bytes[7] != '0') { out.error = "Not an S-760/S-770 sound disk"; return false; }
    out.bytes = std::move (bytes);
    const auto& d = out.bytes;
    out.label = trimRight (std::string ((const char*) &d[0x20], 32));
    while (! out.label.empty() && out.label.front() == ' ') out.label.erase (out.label.begin());

    const int nPerf = std::min (64, u16le (d, 0x108)), nPatch = std::min (128, u16le (d, 0x10a)),
              nPartial = std::min (256, u16le (d, 0x10c)), nSample = std::min (512, u16le (d, 0x10e));

    std::vector<size_t> volAt;
    for (size_t o = 0x180; o + 16 <= 0x4e00 && validName (&d[o]); o += 0x20) volAt.push_back (o);       // volume list
    const bool noVol = volAt.empty() && (nPatch > 0 || nPartial > 0 || nSample > 0);                   // only patches / partials / samples (L706_1/2, L707_3/4; item 59)
    if (noVol) volAt.push_back (0);
    for (size_t o : volAt)
    {
        DiskVolume v;
        v.noVol = noVol;
        const std::string n = noVol ? std::string() : nameAt (d, o);
        v.id = noVol ? std::string() : trimRight (n.substr (0, 3)); v.name = n.size() > 4 ? n.substr (4) : "";
        v.nPerf = nPerf; v.nPatch = nPatch; v.nPartial = nPartial; v.nSample = nSample;
        for (int i = 0; i < nPerf; ++i)  if (validName (&d[0x4e00 + (size_t) i * 0x100])) v.perfNames.push_back (nameAt (d, 0x4e00 + (size_t) i * 0x100));
        for (int i = 0; i < nPatch; ++i) if (validName (&d[0x8e00 + (size_t) i * 0x100])) v.patchNames.push_back (nameAt (d, 0x8e00 + (size_t) i * 0x100));
        for (int i = 0; i < nPatch; ++i) if (validName (&d[0x8e00 + (size_t) i * 0x100])) v.patchPc.push_back (d[0x8e00 + (size_t) i * 0x100 + 0x10] & 0x7f);
        static const auto rateOf = [] (int code) { return code == 1 ? 44100.0 : code == 2 ? 32000.0 : 48000.0; };   // fitted to the times of a real S-760 (codes 0 and 4 = 48 kHz)
        {   // sample records: 10 per 0x200 sector (0x30 bytes); start / release end are word addresses in bytes 1-3 (LE) of the 4 byte fields at +0x10 / +0x20
            double words = 0;
            for (int n = 0; n < nSample; ++n)
            {
                const size_t o = 0x18e00 + (size_t) (n / 10) * 0x200 + (size_t) (n % 10) * 0x30;
                if (o + 0x30 > d.size()) continue;
                auto w = [&] (size_t i) { return (long) (d[o + i + 1] | (d[o + i + 2] << 8) | (d[o + i + 3] << 16)); };
                if (w (0x20) > w (0x10)) words += (double) (w (0x20) - w (0x10)) / rateOf (d[o + 0x2c] & 15);
            }
            v.usedSec = words;
            for (int n = 0; n < nSample; ++n)
            {
                const size_t o = 0x18e00 + (size_t) (n / 10) * 0x200 + (size_t) (n % 10) * 0x30;
                if (o + 0x30 > d.size()) break;
                DiskVolume::Smp sm;
                for (int k = 0; k < 16; ++k) { const char ch = (char) d[o + (size_t) k]; sm.name += ((ch >= 32 && ch < 127) || ch == 0x7f) ? ch : ' '; }
                auto w = [&] (size_t i) { return (long) (d[o + i + 1] | (d[o + i + 2] << 8) | (d[o + i + 3] << 16)); };
                sm.sec = (w (0x20) > w (0x10) ? (double) (w (0x20) - w (0x10)) : 0.0) / rateOf (d[o + 0x2c] & 15);
                sm.key = d[o + 0x2d] & 0x7f;
                sm.fcode = d[o + 0x2c] & 15; sm.loopMode = d[o + 0x24]; sm.blocks = d[o + 0x2a] | (d[o + 0x2b] << 8);
                sm.words = w (0x20) + 1; sm.susS = w (0x14); sm.susE = w (0x18); sm.relS = w (0x1c); sm.loopStartW = sm.susS; sm.loopEndW = sm.susE; sm.startW = w (0x10); sm.relE = w (0x20);
                sm.lpTune = (int) (int8_t) d[o + 0x26]; sm.rlTune = (int) (int8_t) d[o + 0x27];                 // Table 5: sustain / release loop tune -50..+50
                sm.raw.assign (d.begin() + (long) o, d.begin() + (long) o + 0x30);
                v.samples.push_back (sm);
            }
        }
        loadWaves (d, v);
        for (int i = 0; i < nPartial; ++i)                                       // partials: four sample slots of 16 bytes (u16 sample, velocity range at +7 / +9)
        {
            DiskVolume::Partial pt;
            const size_t o = 0x10e00 + (size_t) i * 0x80;
            if (o + 0x80 > d.size()) break;
            for (int k = 0; k < 4; ++k)
            {
                const size_t q = o + 0x10 + (size_t) k * 0x10;
                const int sidx = d[q] | (d[q + 1] << 8);
                pt.smp[k] = sidx < (int) v.samples.size() ? sidx : -1;
                pt.velLo[k] = std::max (1, (int) d[q + 7]); pt.velHi[k] = std::min (127, std::max (1, (int) d[q + 9]));
            }
            auto sb = [&] (size_t i) { return (int) (int8_t) d[o + i]; };
            for (int k = 0; k < 4; ++k)                                           // SMT slot k: +3 level, +4 pan, +5 coarse tune, +6 fine tune (signed)
            {
                const size_t q = 0x10 + (size_t) k * 0x10;
                pt.kf[k] = sb (q + 2); pt.fadeL[k] = d[o + q + 8] & 0x7f; pt.fadeH[k] = d[o + q + 10] & 0x7f;
                pt.slotLevel[k] = d[o + q + 3] & 0x7f; pt.slotPan[k] = sb (q + 4); pt.tune[k] = sb (q + 5) * 100 + sb (q + 6);
            }
            pt.level = d[o + 0x1e] & 0x7f;
            pt.outA = (int) (int8_t) d[o + 0x1c]; pt.pan = sb (0x2c); pt.coarse = sb (0x2d); pt.fine = sb (0x2e); pt.smtVel = d[o + 0x2f] & 1;   // Partial Common (Table 4): out assign, panning, coarse / fine tune, SMT velocity ctrl
            pt.lfoKF = sb (0x74); pt.lfoDetune = d[o + 0x75] & 0x7f;                                                                      // LFO delay KF, detune
            for (int k = 0; k < 16; ++k) { const char ch = (char) d[o + (size_t) k]; pt.name += (ch >= 32 && ch < 127) ? ch : ' '; }
            pt.tvfCurve = 1 + (d[o + 0x4e] & 3); pt.tvfCurveSens = sb (0x4f); pt.tvfTimeVel = sb (0x50); pt.tvfKfPt = d[o + 0x5c] & 0x7f;
            pt.tvfPitch = sb (0x5b); pt.tvfKeyF = sb (0x5d); pt.tvfCutKF = sb (0x5f); pt.tvfRVel = sb (0x7a);       // MIDI Implementation Table 4 (15.12.): 0x5b ENV Pitch Depth, 0x5d ENV Time KF, 0x5e ENV Depth KF, 0x5f TVF Cutoff KF, 0x7a TVF Release Velocity Sens
            pt.tvaCurve = 1 + (d[o + 0x60] & 3); pt.tvaCurveSens = sb (0x61); pt.tvaTimeVel = sb (0x62); pt.tvaKfPt = d[o + 0x6c] & 0x7f;
            pt.tvaKeyF = sb (0x6d); pt.tvaLevelKF = sb (0x6f); pt.tvaRVel = sb (0x7b);                              // Table 4: 0x6b / 0x6e dummy, 0x6d TVA ENV Time KF, 0x6f TVA Level KF, 0x7b TVA Release Velocity Sens
            pt.tvfMode = sb (0x4b); pt.tvfCut = d[o + 0x4c] & 0x7f; pt.tvfRes = d[o + 0x4d] & 0x7f; pt.tvfVel = sb (0x51); pt.tvfDepth = sb (0x5a);
            for (int k = 0; k < 4; ++k) { pt.tvfL[k] = d[o + 0x52 + (size_t) k] & 0x7f; pt.tvfT[k] = d[o + 0x56 + (size_t) k] & 0x7f; }
            pt.lfoWave = d[o + 0x70] & 7; pt.lfoRate = d[o + 0x71] & 0x7f; pt.lfoSync = d[o + 0x72] & 1; pt.lfoDelay = d[o + 0x73] & 0x7f;
            pt.lfoPitch = sb (0x76); pt.lfoTvf = sb (0x77); pt.lfoTva = sb (0x78);
            for (int k = 0; k < 4; ++k) { pt.tvaL[k] = d[o + 0x63 + (size_t) k] & 0x7f; pt.tvaT[k] = d[o + 0x67 + (size_t) k] & 0x7f; }
            pt.raw.assign (d.begin() + (long) o, d.begin() + (long) o + 0x80);
            v.partials.push_back (pt);
        }
        for (int i = 0; i < nPatch && i < (int) v.patchNames.size(); ++i)       // patches: partial number per key at +0x20 (key 21-108)
        {
            std::array<int16_t, 88> km;
            for (int k = 0; k < 88; ++k) { const int b = d[0x8e00 + (size_t) i * 0x100 + 0x20 + (size_t) k]; km[(size_t) k] = (b == 0xff || b >= (int) v.partials.size()) ? -1 : b; }
            v.patchKey.push_back (km);
            const size_t po = 0x8e00 + (size_t) i * 0x100;
            DiskVolume::PatchInfo pi;
            pi.pan = (int8_t) d[po + 0x12]; pi.level = d[po + 0x13] & 0x7f; pi.octave = (int8_t) d[po + 0x18];
            pi.coarse = (int8_t) d[po + 0x19]; pi.fine = (int8_t) d[po + 0x1a]; pi.tune = pi.coarse * 100 + pi.fine; pi.cutoff = (int8_t) d[po + 0x16];
            pi.outA = std::min (12, (int) (d[po + 0x1f] & 0x7f)); pi.prio = d[po + 0x15] & 1; pi.analog = d[po + 0x1e] & 0x7f; pi.oneShot = d[po + 0xfd] & 1;
            pi.smtSel = std::max (-1, std::min (3, (int) (int8_t) d[po + 0x1b])); pi.smtSens = (int8_t) d[po + 0x1c]; pi.ctrlSel = d[po + 0xf0] & 0x7f; pi.bendUp = d[po + 0xe0] & 0x7f; pi.bendDown = d[po + 0xe1] & 0x7f;
            for (int r = 0; r < 8; ++r) for (int c = 0; c < 4; ++c) if (DiskVolume::kCtlOff[r][c]) pi.ctl[r][c] = (int8_t) d[po + (size_t) DiskVolume::kCtlOff[r][c]];
            pi.reso = (int8_t) d[po + 0xef]; pi.attack = (int8_t) d[po + 0xf8]; pi.release = (int8_t) d[po + 0xf9]; pi.vsens = (int8_t) d[po + 0x17];
            for (int k = 0; k < 88; ++k) pi.type[k] = d[po + 0x80 + (size_t) k];
            pi.raw.assign (d.begin() + (long) po, d.begin() + (long) po + 0x100);
            v.patchInfo.push_back (pi);
        }
        if (nPerf > 0 && ! v.perfNames.empty())                                  // performance record: +0x10 patch per part (0xff = off), +0x30 channel nibbles (low first)
            for (int p = 0; p < 16; ++p)
            {
                const uint8_t pp = d[0x4e00 + 0x10 + (size_t) p], cb = d[0x4e00 + 0x30 + (size_t) p / 2];
                v.partPatch[p] = (pp != 0xff && pp < (int) v.patchNames.size()) ? pp : -1;
                v.partChan[p] = (d[0x4e00 + 0x40 + (size_t) p] & 0x80) ? ((p & 1) ? cb >> 4 : cb & 15) + 1 : 0;      // MIDI Impl. Table 2: level bit 7 = MIDI ch On (0 = Off)
                v.partLevel[p] = d[0x4e00 + 0x40 + (size_t) p] & 0x7f;
                v.hasMap = true;
            }
        for (int i = 0; i < nPerf; ++i)                                         // all performances: patch / channel / level of the 16 parts
        {
            const size_t o = 0x4e00 + (size_t) i * 0x100;
            if (o + 0x100 > d.size() || ! validName (&d[o])) continue;
            DiskVolume::PerfMap m;
            for (int p = 0; p < 16; ++p)
            {
                const uint8_t pp = d[o + 0x10 + (size_t) p], cb = d[o + 0x30 + (size_t) p / 2];
                m.patch[p] = (pp != 0xff && pp < (int) v.patchNames.size()) ? pp : -1;
                m.chan[p] = (d[o + 0x40 + (size_t) p] & 0x80) ? ((p & 1) ? cb >> 4 : cb & 15) + 1 : 0;
                m.level[p] = d[o + 0x40 + (size_t) p] & 0x7f;
            }
            m.raw.assign (d.begin() + (long) o, d.begin() + (long) o + 0x100);
            v.perfMaps.push_back (m);
        }
        out.volumes.push_back (std::move (v));
    }
    if (out.volumes.empty()) { out.error = "No volume on this disk"; return false; }
    out.ok = true;
    return true;
}

static std::string trimName (std::string n) { while (! n.empty() && n.back() == ' ') n.pop_back(); return n; }

// Number of sounds of s (perfs, patches, partials, samples) whose name already exists in d ("Same Name!")
int sameNameCount (const DiskVolume& d, const DiskVolume& s)
{
    int n = 0;
    auto cnt = [&] (const std::vector<std::string>& a, const std::vector<std::string>& b) { for (const auto& x : b) for (const auto& y : a) if (trimName (x) == trimName (y)) { ++n; break; } };
    cnt (d.perfNames, s.perfNames); cnt (d.patchNames, s.patchNames);
    for (const auto& x : s.partials) for (const auto& y : d.partials) if (trimName (x.name) == trimName (y.name)) { ++n; break; }
    for (const auto& x : s.samples) for (const auto& y : d.samples) if (trimName (x.name) == trimName (y.name)) { ++n; break; }
    return n;
}

// Adds the sounds of volume s to the internal memory d (Load with "Clear Internal Memory: No"): samples / partials / patches are renumbered behind the existing ones.
// policy 0: everything is added; 1 (Same Name! Overwrite? Yes / Overwrite Switch On): sounds with an identical name replace the old ones; 2 (No): they are not loaded, the new upper sounds use the old ones
void appendVolume (DiskVolume& d, const DiskVolume& s, int policy)
{
    const int nS = (int) d.samples.size(), nPa = (int) d.partials.size(), nPt = (int) d.patchKey.size();
    const int blk = (int) (d.mem.size() / kBlockWords);
    d.patchPc.resize ((size_t) nPt, 0); d.patchInfo.resize ((size_t) nPt);
    auto find = [&] (const std::string& nm, int cnt, auto nameOf) { if (policy == 0) return -1; for (int i = 0; i < cnt; ++i) if (trimName (nameOf (i)) == trimName (nm)) return i; return -1; };
    d.mem.insert (d.mem.end(), s.mem.begin(), s.mem.end()); d.have.insert (d.have.end(), s.have.begin(), s.have.end());
    std::vector<int> smap (s.samples.size()), pmap (s.partials.size()), tmap (s.patchKey.size());
    int add = 0;
    for (size_t j = 0; j < s.samples.size(); ++j)
    {
        auto sm = s.samples[j]; sm.startBlock += blk;
        const int e = find (sm.name, nS, [&] (int i) { return d.samples[(size_t) i].name; });
        if (e >= 0) { if (policy == 1) d.samples[(size_t) e] = std::move (sm); smap[j] = e; }
        else { d.samples.push_back (std::move (sm)); smap[j] = nS + add++; }
    }
    const int addS = add; (void) addS; add = 0;
    for (size_t j = 0; j < s.partials.size(); ++j)
    {
        auto p = s.partials[j];
        for (int k = 0; k < 4; ++k) if (p.smp[k] >= 0 && p.smp[k] < (int) smap.size()) p.smp[k] = smap[(size_t) p.smp[k]];
        const int e = find (p.name, nPa, [&] (int i) { return d.partials[(size_t) i].name; });
        if (e >= 0) { if (policy == 1) d.partials[(size_t) e] = std::move (p); pmap[j] = e; }
        else { d.partials.push_back (std::move (p)); pmap[j] = nPa + add++; }
    }
    add = 0;
    for (size_t i = 0; i < s.patchKey.size(); ++i)
    {
        auto k = s.patchKey[i]; for (auto& e : k) if (e >= 0 && e < (int) pmap.size()) e = (int16_t) pmap[(size_t) e];
        const std::string nm = i < s.patchNames.size() ? s.patchNames[i] : std::string();
        const int e = find (nm, (int) d.patchNames.size(), [&] (int q) { return d.patchNames[(size_t) q]; });
        const int pc = i < s.patchPc.size() ? s.patchPc[i] : 0;
        const auto pi = i < s.patchInfo.size() ? s.patchInfo[i] : DiskVolume::PatchInfo();
        if (e >= 0 && e < (int) d.patchKey.size()) { if (policy == 1) { d.patchKey[(size_t) e] = k; d.patchPc[(size_t) e] = pc; d.patchInfo[(size_t) e] = pi; } tmap[i] = e; }
        else { d.patchKey.push_back (k); d.patchPc.push_back (pc); d.patchInfo.push_back (pi); d.patchNames.push_back (nm); tmap[i] = nPt + add++; }
    }
    int nNewPerf = 0;
    for (size_t i = 0; i < s.perfMaps.size(); ++i)
    {
        auto m = s.perfMaps[i]; for (int q = 0; q < 16; ++q) if (m.patch[q] >= 0 && m.patch[q] < (int) tmap.size()) m.patch[q] = tmap[(size_t) m.patch[q]];
        const std::string nm = i < s.perfNames.size() ? s.perfNames[i] : std::string();
        const int e = find (nm, (int) std::min (d.perfNames.size(), d.perfMaps.size()), [&] (int q) { return d.perfNames[(size_t) q]; });
        if (e >= 0) { if (policy == 1) d.perfMaps[(size_t) e] = m; }
        else { d.perfMaps.push_back (m); d.perfNames.push_back (nm); ++nNewPerf; }
    }
    d.nPerf += nNewPerf; d.nPatch += add; d.nPartial += (int) d.partials.size() - nPa; d.nSample += (int) d.samples.size() - nS;
    if (policy == 0) d.usedSec += s.usedSec;
    else { double u = 0; for (const auto& sm : d.samples) u += (double) sm.words / 44100.0; d.usedSec = u; }
    if (s.hasMap)
    {
        d.hasMap = true;
        for (int i = 0; i < 16; ++i) { d.partPatch[i] = s.partPatch[i] >= 0 && s.partPatch[i] < (int) tmap.size() ? tmap[(size_t) s.partPatch[i]] : -1; d.partChan[i] = s.partChan[i]; d.partLevel[i] = s.partLevel[i]; }
    }
}

const int DiskVolume::kCtlOff[8][4] = { { 0, 0xe4, 0, 0xf1 }, { 0xe3, 0xe6, 0, 0xf2 }, { 0xe2, 0xe5, 0, 0xf3 }, { 0, 0xe7, 0xeb, 0xf4 },
    { 0, 0xe8, 0xec, 0xf5 }, { 0, 0xea, 0xee, 0xf6 }, { 0, 0xe9, 0xed, 0xf7 }, { 0, 0xfa, 0xfb, 0xfc } };

void patchCommon (const DiskVolume& v, std::vector<uint8_t>& d, size_t count)
{
    for (size_t i = 0; i < count && i < v.patchInfo.size(); ++i)
    {
        const size_t o = 0x8e00 + i * 0x100;
        if (o + 0x100 > d.size()) break;
        const auto& p = v.patchInfo[i];
        auto s8 = [&] (size_t k, int val) { if ((int) (int8_t) d[o + k] != val) d[o + k] = (uint8_t) (int8_t) val; };
        auto u7 = [&] (size_t k, int val) { if ((int) (d[o + k] & 0x7f) != val) d[o + k] = (uint8_t) ((d[o + k] & 0x80) | (val & 0x7f)); };
        if (i < v.patchPc.size()) u7 (0x10, v.patchPc[i]);
        s8 (0x12, p.pan); u7 (0x13, p.level); u7 (0x15, p.prio); s8 (0x16, p.cutoff); s8 (0x17, p.vsens); s8 (0x18, p.octave);
        s8 (0x19, p.coarse); s8 (0x1a, p.fine); u7 (0x1e, p.analog); u7 (0x1f, p.outA);
        s8 (0x1b, p.smtSel); s8 (0x1c, p.smtSens); u7 (0xf0, p.ctrlSel); u7 (0xe0, p.bendUp); u7 (0xe1, p.bendDown);
        for (int r = 0; r < 8; ++r) for (int c = 0; c < 4; ++c) if (DiskVolume::kCtlOff[r][c]) s8 ((size_t) DiskVolume::kCtlOff[r][c], p.ctl[r][c]);
        for (size_t k = 0; k < 88; ++k)
        {
            const int pa = i < v.patchKey.size() ? v.patchKey[i][k] : -1;
            d[o + 0x20 + k] = pa < 0 ? 0xff : (uint8_t) pa; d[o + 0x80 + k] = p.type[k];
        }
        s8 (0xef, p.reso); s8 (0xf8, p.attack); s8 (0xf9, p.release); u7 (0xfd, p.oneShot);
    }
}

void patchPartials (const DiskVolume& v, std::vector<uint8_t>& d)
{
    for (size_t i = 0; i < v.partials.size(); ++i)
    {
        const size_t o = 0x10e00 + i * 0x80;
        if (o + 0x80 > d.size()) break;
        const auto& p = v.partials[i];
        auto s8 = [&] (size_t k, int val) { if ((int) (int8_t) d[o + k] != val) d[o + k] = (uint8_t) (int8_t) val; };                 // signed byte
        auto u7 = [&] (size_t k, int val) { if ((int) (d[o + k] & 0x7f) != val) d[o + k] = (uint8_t) ((d[o + k] & 0x80) | (val & 0x7f)); };   // 7 bit value
        s8 (0x4b, p.tvfMode); u7 (0x4c, p.tvfCut); u7 (0x4d, p.tvfRes);
        if (1 + (d[o + 0x4e] & 3) != p.tvfCurve) d[o + 0x4e] = (uint8_t) ((d[o + 0x4e] & ~3) | ((p.tvfCurve - 1) & 3));
        s8 (0x4f, p.tvfCurveSens); s8 (0x50, p.tvfTimeVel); s8 (0x51, p.tvfVel);
        for (int k = 0; k < 4; ++k) { u7 (0x52 + (size_t) k, p.tvfL[k]); u7 (0x56 + (size_t) k, p.tvfT[k]); }
        s8 (0x5a, p.tvfDepth); s8 (0x5b, p.tvfPitch); u7 (0x5c, p.tvfKfPt); s8 (0x5d, p.tvfKeyF); s8 (0x5f, p.tvfCutKF); s8 (0x7a, p.tvfRVel);   // offsets: MIDI Implementation Table 4
        if (1 + (d[o + 0x60] & 3) != p.tvaCurve) d[o + 0x60] = (uint8_t) ((d[o + 0x60] & ~3) | ((p.tvaCurve - 1) & 3));
        s8 (0x61, p.tvaCurveSens); s8 (0x62, p.tvaTimeVel);
        for (int k = 0; k < 4; ++k) { u7 (0x63 + (size_t) k, p.tvaL[k]); u7 (0x67 + (size_t) k, p.tvaT[k]); }
        u7 (0x6c, p.tvaKfPt); s8 (0x6d, p.tvaKeyF); s8 (0x6f, p.tvaLevelKF); s8 (0x7b, p.tvaRVel);
        s8 (0x1c, p.outA); s8 (0x2c, p.pan); s8 (0x2d, p.coarse); s8 (0x2e, p.fine); u7 (0x2f, p.smtVel); s8 (0x74, p.lfoKF); u7 (0x75, p.lfoDetune);
        u7 (0x1e, p.level); u7 (0x70, p.lfoWave); u7 (0x71, p.lfoRate); u7 (0x72, p.lfoSync); u7 (0x73, p.lfoDelay); s8 (0x76, p.lfoPitch); s8 (0x77, p.lfoTvf); s8 (0x78, p.lfoTva);   // Partial Common / LFO (Table 4)
        for (int k = 0; k < 4; ++k)                                                            // SMT slots: level, pan, coarse / fine, velocity range, fades, key follow (same bytes as the reader)
        {
            const size_t q = 0x10 + (size_t) k * 0x10;
            if (p.smp[k] < 0) continue;
            s8 (q + 2, p.kf[k]); u7 (q + 3, p.slotLevel[k]); s8 (q + 4, p.slotPan[k]);
            const int co = (int) std::lround (p.tune[k] / 100.0), fi = p.tune[k] - co * 100;
            if ((int) (int8_t) d[o + q + 5] * 100 + (int) (int8_t) d[o + q + 6] != p.tune[k] && fi >= -50 && fi <= 50) { s8 (q + 5, co); s8 (q + 6, fi); }   // only when the tune was edited (18 / +50 and 19 / -50 are the same pitch)
            u7 (q + 7, p.velLo[k]); u7 (q + 8, p.fadeL[k]); u7 (q + 9, p.velHi[k]); u7 (q + 10, p.fadeH[k]);
        }
    }
}
}

namespace s760
{
// ---------------------------------------------------------------------------------------------
// Disk Save (18.12.): the records in floppy form. A real S-760 copies these records unchanged to the hard disk
// (measured: HD10 before / after saving L701, Docs/HD_Schreibformat.md), so a loaded record is taken as it was
// and only what was edited is written into it.
std::vector<int16_t> sampleBlocks (const DiskVolume& v, int s)
{
    std::vector<int16_t> out;
    if (s < 0 || s >= (int) v.samples.size()) return out;
    const auto& sm = v.samples[(size_t) s];
    const size_t n = sm.pcm.size(), nb = (n + (size_t) kBlockWords - 1) / (size_t) kBlockWords;
    out.assign (nb * (size_t) kBlockWords, 0);
    const size_t m0 = (size_t) std::max (0, sm.startBlock) * (size_t) kBlockWords;
    const bool memOk = sm.startBlock >= 0 && m0 + out.size() <= v.mem.size();
    for (size_t i = 0; i < out.size(); ++i) out[i] = i < n ? sm.pcm[i] : (memOk ? v.mem[m0 + i] : 0);   // tail of the last block: as loaded
    return out;
}

static void put24 (std::vector<uint8_t>& d, size_t o, long val) { d[o + 1] = (uint8_t) (val & 0xff); d[o + 2] = (uint8_t) ((val >> 8) & 0xff); d[o + 3] = (uint8_t) ((val >> 16) & 0xff); }
static long get24 (const std::vector<uint8_t>& d, size_t o) { return (long) (d[o + 1] | (d[o + 2] << 8) | (d[o + 3] << 16)); }
static void putName (std::vector<uint8_t>& d, size_t o, const std::string& n) { for (size_t k = 0; k < 16; ++k) d[o + k] = (uint8_t) (k < n.size() ? n[k] : ' '); }

std::vector<uint8_t> buildRecords (const DiskVolume& v)
{
    std::vector<uint8_t> d (0x1f800, 0);
    const int nPerf = std::min (64, (int) v.perfMaps.size()), nPatch = std::min (128, (int) v.patchKey.size()), nPart = std::min (256, (int) v.partials.size()), nSmp = std::min (530, (int) v.samples.size());
    d[0x108] = (uint8_t) nPerf; d[0x10a] = (uint8_t) nPatch; d[0x10c] = (uint8_t) nPart; d[0x10d] = (uint8_t) (nPart >> 8); d[0x10e] = (uint8_t) nSmp; d[0x10f] = (uint8_t) (nSmp >> 8);
    for (int i = 0; i < nSmp; ++i)                                           // samples
    {
        const auto& sm = v.samples[(size_t) i];
        const size_t o = 0x18e00 + (size_t) (i / 10) * 0x200 + (size_t) (i % 10) * 0x30;
        if (sm.raw.size() == 0x30) std::copy (sm.raw.begin(), sm.raw.end(), d.begin() + (long) o);
        putName (d, o, sm.name);
        const long last = sm.pcm.empty() ? std::max (0L, sm.words - 1) : (long) sm.pcm.size() - 1;
        const long relE = sm.relE >= 0 ? std::min (sm.relE, last) : last;
        auto f24 = [&] (size_t k, long val) { if (get24 (d, o + k) != val) put24 (d, o + k, val); };
        f24 (0x10, sm.startW); f24 (0x14, sm.susS); f24 (0x18, sm.susE); f24 (0x1c, sm.relS); f24 (0x20, relE);
        d[o + 0x24] = (uint8_t) sm.loopMode; d[o + 0x26] = (uint8_t) (int8_t) sm.lpTune; d[o + 0x27] = (uint8_t) (int8_t) sm.rlTune;
        const int nb = sm.pcm.empty() ? sm.blocks : (int) ((sm.pcm.size() + (size_t) kBlockWords - 1) / (size_t) kBlockWords);
        d[o + 0x2a] = (uint8_t) nb; d[o + 0x2b] = (uint8_t) (nb >> 8);
        if ((d[o + 0x2c] & 15) != (sm.fcode & 15)) d[o + 0x2c] = (uint8_t) ((d[o + 0x2c] & 0xf0) | (sm.fcode & 15));
        if ((d[o + 0x2d] & 0x7f) != (sm.key & 0x7f)) d[o + 0x2d] = (uint8_t) ((d[o + 0x2d] & 0x80) | (sm.key & 0x7f));
    }
    for (int i = 0; i < nPart; ++i)                                          // partials: sample numbers, name; the edited values follow (patchPartials)
    {
        const auto& p = v.partials[(size_t) i];
        const size_t o = 0x10e00 + (size_t) i * 0x80;
        if (p.raw.size() == 0x80) std::copy (p.raw.begin(), p.raw.end(), d.begin() + (long) o);
        else for (int k = 0; k < 4; ++k) { d[o + 0x10 + (size_t) k * 0x10 + 7] = 1; d[o + 0x10 + (size_t) k * 0x10 + 9] = 127; }   // new: velocity 1-127
        putName (d, o, p.name);
        for (int k = 0; k < 4; ++k) { const int s = p.smp[k] >= 0 && p.smp[k] < nSmp ? p.smp[k] : 0xffff; d[o + 0x10 + (size_t) k * 0x10] = (uint8_t) s; d[o + 0x11 + (size_t) k * 0x10] = (uint8_t) (s >> 8); }
    }
    for (int i = 0; i < nPatch; ++i)
    {
        const size_t o = 0x8e00 + (size_t) i * 0x100;
        if (i < (int) v.patchInfo.size() && v.patchInfo[(size_t) i].raw.size() == 0x100) std::copy (v.patchInfo[(size_t) i].raw.begin(), v.patchInfo[(size_t) i].raw.end(), d.begin() + (long) o);
        putName (d, o, i < (int) v.patchNames.size() ? v.patchNames[(size_t) i] : std::string ("NEW:Unnamed"));
    }
    patchPartials (v, d);
    patchCommon (v, d, (size_t) nPatch);
    for (int i = 0; i < nPerf; ++i)                                          // performances: name, patch / MIDI channel / level of the parts
    {
        const auto& m = v.perfMaps[(size_t) i];
        const size_t o = 0x4e00 + (size_t) i * 0x100;
        if (m.raw.size() == 0x100) std::copy (m.raw.begin(), m.raw.end(), d.begin() + (long) o);
        putName (d, o, i < (int) v.perfNames.size() ? v.perfNames[(size_t) i] : std::string ("NEW:Unnamed"));
        for (int q = 0; q < 16; ++q)
        {
            d[o + 0x10 + (size_t) q] = m.patch[q] >= 0 && m.patch[q] < nPatch ? (uint8_t) m.patch[q] : 0xff;
            if (m.chan[q] > 0) { uint8_t& cb = d[o + 0x30 + (size_t) q / 2]; const int c = (m.chan[q] - 1) & 15; cb = (q & 1) ? (uint8_t) ((cb & 0x0f) | (c << 4)) : (uint8_t) ((cb & 0xf0) | c); }
            d[o + 0x40 + (size_t) q] = (uint8_t) ((m.chan[q] > 0 ? 0x80 : 0) | (m.level[q] & 0x7f));
        }
    }
    return d;
}
}

namespace s760
{
// ---------------------------------------------------------------------------------------------
// Non-volatile internal memory (user 12.12.): the whole DiskVolume of the internal memory as one
// binary image ("S7M1"), so that what was loaded is still there after the next start. Every field
// of DiskVolume is written; add new fields only at the end (version) so older files still load.
namespace
{
struct MW
{
    std::vector<uint8_t> b;
    void u8 (uint8_t v) { b.push_back (v); }
    void i32 (int32_t v) { for (int i = 0; i < 4; ++i) b.push_back ((uint8_t) ((uint32_t) v >> (8 * i))); }
    void i64 (int64_t v) { for (int i = 0; i < 8; ++i) b.push_back ((uint8_t) ((uint64_t) v >> (8 * i))); }
    void f64 (double v) { int64_t r; std::memcpy (&r, &v, 8); i64 (r); }
    void str (const std::string& s) { i32 ((int32_t) s.size()); b.insert (b.end(), s.begin(), s.end()); }
    void vi16 (const std::vector<int16_t>& v) { i64 ((int64_t) v.size()); for (int16_t x : v) { b.push_back ((uint8_t) x); b.push_back ((uint8_t) ((uint16_t) x >> 8)); } }
    void vu8 (const std::vector<uint8_t>& v) { i64 ((int64_t) v.size()); b.insert (b.end(), v.begin(), v.end()); }
    void ia (const int* p, int n) { for (int i = 0; i < n; ++i) i32 (p[i]); }
};
struct MR
{
    const std::vector<uint8_t>& b; size_t o = 0; bool bad = false;
    explicit MR (const std::vector<uint8_t>& x) : b (x) {}
    bool need (size_t n) { if (bad || o + n > b.size()) { bad = true; return false; } return true; }
    uint8_t u8() { return need (1) ? b[o++] : 0; }
    int32_t i32() { if (! need (4)) return 0; uint32_t v = 0; for (int i = 0; i < 4; ++i) v |= (uint32_t) b[o++] << (8 * i); return (int32_t) v; }
    int64_t i64() { if (! need (8)) return 0; uint64_t v = 0; for (int i = 0; i < 8; ++i) v |= (uint64_t) b[o++] << (8 * i); return (int64_t) v; }
    double f64() { const int64_t r = i64(); double v; std::memcpy (&v, &r, 8); return v; }
    std::string str() { const int32_t n = i32(); if (n < 0 || ! need ((size_t) n)) { bad = true; return {}; } std::string s ((const char*) &b[o], (size_t) n); o += (size_t) n; return s; }
    std::vector<int16_t> vi16() { const int64_t n = i64(); if (n < 0 || ! need ((size_t) n * 2)) { bad = true; return {}; } std::vector<int16_t> v ((size_t) n); for (auto& x : v) { x = (int16_t) (b[o] | (b[o + 1] << 8)); o += 2; } return v; }
    std::vector<uint8_t> vu8() { const int64_t n = i64(); if (n < 0 || ! need ((size_t) n)) { bad = true; return {}; } std::vector<uint8_t> v (b.begin() + (long) o, b.begin() + (long) o + n); o += (size_t) n; return v; }
    void ia (int* p, int n) { for (int i = 0; i < n; ++i) p[i] = i32(); }
    size_t count (size_t maxN) { const int64_t n = i64(); if (n < 0 || (size_t) n > maxN) { bad = true; return 0; } return (size_t) n; }
};
constexpr int32_t kMemMagic = 0x314d3753;      // "S7M1"
constexpr int32_t kMemVersion = 2;                     // 2 (18.12.): the raw records
}

static std::vector<uint8_t> buildMemory (const DiskVolume& v, bool waves)
{
    static const std::vector<int16_t> none;
    MW w; w.i32 (kMemMagic); w.i32 (kMemVersion);
    w.str (v.id); w.str (v.name); w.i32 (v.nPerf); w.i32 (v.nPatch); w.i32 (v.nPartial); w.i32 (v.nSample);
    w.ia (v.partPatch, 16); w.ia (v.partChan, 16); w.ia (v.partLevel, 16);
    w.i64 ((int64_t) v.patchPc.size()); for (int x : v.patchPc) w.i32 (x);
    w.f64 (v.usedSec);
    w.i64 ((int64_t) v.samples.size());
    for (const auto& s : v.samples)
    {
        w.str (s.name); w.f64 (s.sec); w.i32 (s.key); w.i32 (s.fcode); w.i32 (s.loopMode); w.i32 (s.blocks);
        w.i64 (s.words); w.i64 (s.loopStartW); w.i64 (s.loopEndW); w.vi16 (waves ? s.pcm : none); w.i32 (s.startBlock); w.i32 (s.haveBlocks); w.u8 (s.complete ? 1 : 0);
        w.i64 (s.startW); w.i64 (s.relE); w.i32 (s.loopSm); w.i32 (s.relSm); w.i32 (s.lpFine); w.i32 (s.lpTune); w.i32 (s.rlFine); w.i32 (s.rlTune);
        w.i64 (s.susS); w.i64 (s.susE); w.i64 (s.relS); w.u8 (s.truncated ? 1 : 0); w.f64 (s.period);
    }
    w.i64 ((int64_t) v.partials.size());
    for (const auto& p : v.partials)
    {
        w.ia (p.smp, 4); w.ia (p.velLo, 4); w.ia (p.velHi, 4); w.ia (p.slotLevel, 4); w.ia (p.slotPan, 4); w.ia (p.tune, 4); w.i32 (p.level);
        w.ia (p.kf, 4); w.ia (p.fadeL, 4); w.ia (p.fadeH, 4);
        const int c[] = { p.pan, p.outA, p.coarse, p.fine, p.smtVel, p.lfoDetune, p.lfoKF, p.lfoPan }; w.ia (c, 8);
        w.str (p.name);
        const int t[] = { p.tvfCurve, p.tvfCurveSens, p.tvfTimeVel, p.tvfCutKF, p.tvfKfPt, p.tvfPitch, p.tvfKeyF, p.tvfRVel, p.tvaCurve, p.tvaCurveSens, p.tvaTimeVel, p.tvaLevelKF, p.tvaKfPt, p.tvaKeyF, p.tvaRVel,
                          p.tvfMode, p.tvfCut, p.tvfRes, p.tvfVel, p.tvfDepth, p.lfoWave, p.lfoRate, p.lfoSync, p.lfoDelay, p.lfoPitch, p.lfoTvf, p.lfoTva };
        w.ia (t, (int) (sizeof t / sizeof t[0]));
        w.ia (p.tvfL, 4); w.ia (p.tvfT, 4); w.ia (p.tvaL, 4); w.ia (p.tvaT, 4);
    }
    w.i64 ((int64_t) v.patchInfo.size());
    for (const auto& p : v.patchInfo)
    {
        const int a[] = { p.level, p.pan, p.octave, p.tune, p.cutoff, p.coarse, p.fine, p.outA, p.prio, p.analog, p.oneShot, p.reso, p.attack, p.release, p.vsens, p.smtSel, p.smtSens, p.ctrlSel, p.bendUp, p.bendDown };
        w.ia (a, (int) (sizeof a / sizeof a[0]));
        for (int r = 0; r < 8; ++r) w.ia (p.ctl[r], 4);
        for (int k = 0; k < 88; ++k) w.u8 (p.type[k]);
    }
    w.i64 ((int64_t) v.patchKey.size()); for (const auto& k : v.patchKey) for (int16_t x : k) w.i32 (x);
    w.i64 ((int64_t) v.perfMaps.size()); for (const auto& m : v.perfMaps) { w.ia (m.patch, 16); w.ia (m.chan, 16); w.ia (m.level, 16); }
    w.vi16 (waves ? v.mem : none); w.vu8 (v.have);
    w.i32 (v.diskNo); w.u8 (v.multiDisk ? 1 : 0); w.u8 (v.hasMap ? 1 : 0); w.i32 (v.keyOnMode);
    w.i64 ((int64_t) v.perfNames.size()); for (const auto& s : v.perfNames) w.str (s);
    w.i64 ((int64_t) v.patchNames.size()); for (const auto& s : v.patchNames) w.str (s);
    for (const auto& x : v.samples) w.vu8 (x.raw);                                    // version 2
    for (const auto& x : v.partials) w.vu8 (x.raw);
    for (const auto& x : v.patchInfo) w.vu8 (x.raw);
    for (const auto& x : v.perfMaps) w.vu8 (x.raw);
    w.i32 (0x21444e45);                                                               // "END!"
    return std::move (w.b);
}

std::vector<uint8_t> saveMemory (const DiskVolume& v) { return buildMemory (v, true); }

uint64_t memoryHash (const DiskVolume& v)                                              // cheap change check: all fields + the wave data, without building the big image
{
    uint64_t h = 1469598103934665603ull;
    auto mix = [&] (uint64_t x) { h ^= x; h *= 1099511628211ull; };
    const auto head = buildMemory (v, false);
    for (uint8_t b : head) mix (b);
    for (const auto& s : v.samples) { mix (s.pcm.size()); const size_t n = s.pcm.size(); size_t i = 0; for (; i + 4 <= n; i += 4) { uint64_t x; std::memcpy (&x, &s.pcm[i], 8); mix (x); } for (; i < n; ++i) mix ((uint16_t) s.pcm[i]); }
    mix (v.mem.size());
    return h;
}

bool loadMemory (const std::vector<uint8_t>& bytes, DiskVolume& out)
{
    MR r (bytes);
    if (r.i32() != kMemMagic) return false;
    const int ver = r.i32(); if (ver < 1 || ver > kMemVersion) return false;
    DiskVolume v;
    v.id = r.str(); v.name = r.str(); v.nPerf = r.i32(); v.nPatch = r.i32(); v.nPartial = r.i32(); v.nSample = r.i32();
    r.ia (v.partPatch, 16); r.ia (v.partChan, 16); r.ia (v.partLevel, 16);
    v.patchPc.resize (r.count (100000)); for (auto& x : v.patchPc) x = r.i32();
    v.usedSec = r.f64();
    v.samples.resize (r.count (100000));
    for (auto& s : v.samples)
    {
        s.name = r.str(); s.sec = r.f64(); s.key = r.i32(); s.fcode = r.i32(); s.loopMode = r.i32(); s.blocks = r.i32();
        s.words = (long) r.i64(); s.loopStartW = (long) r.i64(); s.loopEndW = (long) r.i64(); s.pcm = r.vi16(); s.startBlock = r.i32(); s.haveBlocks = r.i32(); s.complete = r.u8() != 0;
        s.startW = (long) r.i64(); s.relE = (long) r.i64(); s.loopSm = r.i32(); s.relSm = r.i32(); s.lpFine = r.i32(); s.lpTune = r.i32(); s.rlFine = r.i32(); s.rlTune = r.i32();
        s.susS = (long) r.i64(); s.susE = (long) r.i64(); s.relS = (long) r.i64(); s.truncated = r.u8() != 0; s.period = r.f64();
        if (r.bad) return false;
    }
    v.partials.resize (r.count (100000));
    for (auto& p : v.partials)
    {
        r.ia (p.smp, 4); r.ia (p.velLo, 4); r.ia (p.velHi, 4); r.ia (p.slotLevel, 4); r.ia (p.slotPan, 4); r.ia (p.tune, 4); p.level = r.i32();
        r.ia (p.kf, 4); r.ia (p.fadeL, 4); r.ia (p.fadeH, 4);
        int c[8]; r.ia (c, 8); p.pan = c[0]; p.outA = c[1]; p.coarse = c[2]; p.fine = c[3]; p.smtVel = c[4]; p.lfoDetune = c[5]; p.lfoKF = c[6]; p.lfoPan = c[7];
        p.name = r.str();
        int* t[] = { &p.tvfCurve, &p.tvfCurveSens, &p.tvfTimeVel, &p.tvfCutKF, &p.tvfKfPt, &p.tvfPitch, &p.tvfKeyF, &p.tvfRVel, &p.tvaCurve, &p.tvaCurveSens, &p.tvaTimeVel, &p.tvaLevelKF, &p.tvaKfPt, &p.tvaKeyF, &p.tvaRVel,
                     &p.tvfMode, &p.tvfCut, &p.tvfRes, &p.tvfVel, &p.tvfDepth, &p.lfoWave, &p.lfoRate, &p.lfoSync, &p.lfoDelay, &p.lfoPitch, &p.lfoTvf, &p.lfoTva };
        for (int* q : t) *q = r.i32();
        r.ia (p.tvfL, 4); r.ia (p.tvfT, 4); r.ia (p.tvaL, 4); r.ia (p.tvaT, 4);
        if (r.bad) return false;
    }
    v.patchInfo.resize (r.count (100000));
    for (auto& p : v.patchInfo)
    {
        int* a[] = { &p.level, &p.pan, &p.octave, &p.tune, &p.cutoff, &p.coarse, &p.fine, &p.outA, &p.prio, &p.analog, &p.oneShot, &p.reso, &p.attack, &p.release, &p.vsens, &p.smtSel, &p.smtSens, &p.ctrlSel, &p.bendUp, &p.bendDown };
        for (int* q : a) *q = r.i32();
        for (int rr = 0; rr < 8; ++rr) r.ia (p.ctl[rr], 4);
        for (int k = 0; k < 88; ++k) p.type[k] = r.u8();
    }
    v.patchKey.resize (r.count (100000)); for (auto& k : v.patchKey) for (auto& x : k) x = (int16_t) r.i32();
    v.perfMaps.resize (r.count (100000)); for (auto& m : v.perfMaps) { r.ia (m.patch, 16); r.ia (m.chan, 16); r.ia (m.level, 16); }
    v.mem = r.vi16(); v.have = r.vu8();
    v.diskNo = r.i32(); v.multiDisk = r.u8() != 0; v.hasMap = r.u8() != 0; v.keyOnMode = r.i32();
    v.perfNames.resize (r.count (100000)); for (auto& s : v.perfNames) s = r.str();
    v.patchNames.resize (r.count (100000)); for (auto& s : v.patchNames) s = r.str();
    if (ver >= 2)
    {
        for (auto& x : v.samples) x.raw = r.vu8();
        for (auto& x : v.partials) x.raw = r.vu8();
        for (auto& x : v.patchInfo) x.raw = r.vu8();
        for (auto& x : v.perfMaps) x.raw = r.vu8();
    }
    if (r.i32() != 0x21444e45 || r.bad) return false;
    out = std::move (v);
    return true;
}

// ---- Disk Load with a Target (item 59) ----
static void collectItems (const DiskVolume& a, int tg, const std::vector<int>& items, std::vector<int>& perfs, std::vector<int>& pats, std::vector<int>& parts, std::vector<int>& smps)
{
    std::vector<char> inPf (a.perfMaps.size()), inPa (a.patchKey.size()), inPt (a.partials.size()), inS (a.samples.size());
    auto add = [] (std::vector<int>& l, std::vector<char>& in, int i) { if (i >= 0 && i < (int) in.size() && ! in[(size_t) i]) { in[(size_t) i] = 1; l.push_back (i); } };
    const bool chain = tg <= 4;
    for (int i : items)
        switch (tg) { case 1: case 7: add (perfs, inPf, i); break; case 2: case 6: add (pats, inPa, i); break; case 3: case 5: add (parts, inPt, i); break; case 4: add (smps, inS, i); break; default: break; }
    if (! chain) return;
    for (int p : perfs) for (int q = 0; q < 16; ++q) add (pats, inPa, a.perfMaps[(size_t) p].patch[q]);
    for (int p : pats) for (int k = 0; k < 88; ++k) add (parts, inPt, a.patchKey[(size_t) p][(size_t) k]);
    for (int p : parts) for (int k = 0; k < 4; ++k) add (smps, inS, a.partials[(size_t) p].smp[k]);
}

DiskVolume pickItems (const DiskVolume& a, int tg, const std::vector<int>& items)
{
    std::vector<int> perfs, pats, parts, smps;
    collectItems (a, tg, items, perfs, pats, parts, smps);
    DiskVolume r; r.hasMap = false;
    std::vector<int> sm (a.samples.size(), -1), pm (a.partials.size(), -1), tm (a.patchKey.size(), -1);
    for (int i : smps)
    {
        auto x = a.samples[(size_t) i];
        const int nb = std::max (0, x.blocks), from = x.startBlock, to = (int) (r.mem.size() / kBlockWords);
        r.mem.resize (r.mem.size() + (size_t) nb * kBlockWords, 0); r.have.resize (r.have.size() + (size_t) nb, 0);
        for (int k = 0; k < nb; ++k)
        {
            const int b = from + k;
            if (b < 0 || b >= (int) a.have.size()) continue;
            r.have[(size_t) (to + k)] = a.have[(size_t) b];
            std::copy (a.mem.begin() + (long) b * kBlockWords, a.mem.begin() + (long) (b + 1) * kBlockWords, r.mem.begin() + (long) (to + k) * kBlockWords);
        }
        x.startBlock = to; r.usedSec += x.sec;
        sm[(size_t) i] = (int) r.samples.size(); r.samples.push_back (std::move (x));
    }
    for (int i : parts)
    {
        auto p = a.partials[(size_t) i];
        for (int k = 0; k < 4; ++k) p.smp[k] = p.smp[k] >= 0 && p.smp[k] < (int) sm.size() ? sm[(size_t) p.smp[k]] : -1;
        pm[(size_t) i] = (int) r.partials.size(); r.partials.push_back (std::move (p));
    }
    for (int i : pats)
    {
        auto k = a.patchKey[(size_t) i]; for (auto& e : k) e = (int16_t) (e >= 0 && e < (int) pm.size() ? pm[(size_t) e] : -1);
        tm[(size_t) i] = (int) r.patchKey.size(); r.patchKey.push_back (k);
        r.patchNames.push_back (i < (int) a.patchNames.size() ? a.patchNames[(size_t) i] : std::string());
        r.patchPc.push_back (i < (int) a.patchPc.size() ? a.patchPc[(size_t) i] : 0);
        r.patchInfo.push_back (i < (int) a.patchInfo.size() ? a.patchInfo[(size_t) i] : DiskVolume::PatchInfo());
    }
    for (int i : perfs)
    {
        auto m = a.perfMaps[(size_t) i]; for (int q = 0; q < 16; ++q) m.patch[q] = m.patch[q] >= 0 && m.patch[q] < (int) tm.size() ? tm[(size_t) m.patch[q]] : -1;
        r.perfMaps.push_back (m); r.perfNames.push_back (i < (int) a.perfNames.size() ? a.perfNames[(size_t) i] : std::string());
    }
    r.nPerf = (int) r.perfMaps.size(); r.nPatch = (int) r.patchKey.size(); r.nPartial = (int) r.partials.size(); r.nSample = (int) r.samples.size();
    r.diskNo = a.diskNo; r.multiDisk = a.multiDisk; r.perDisk = a.perDisk; r.setDisks = a.setDisks;
    if (! r.perfMaps.empty())
    {
        r.hasMap = true;
        for (int q = 0; q < 16; ++q) { r.partPatch[q] = r.perfMaps[0].patch[q]; r.partChan[q] = r.perfMaps[0].chan[q]; r.partLevel[q] = r.perfMaps[0].level[q]; }
    }
    return r;
}

std::vector<std::pair<std::string, double>> itemList (const DiskVolume& a, int tg)
{
    std::vector<std::pair<std::string, double>> out;
    const int n = tg == 1 || tg == 7 ? (int) std::min (a.perfMaps.size(), a.perfNames.size()) : tg == 2 || tg == 6 ? (int) std::min (a.patchKey.size(), a.patchNames.size())
                : tg == 3 || tg == 5 ? (int) a.partials.size() : tg == 4 ? (int) a.samples.size() : 0;
    for (int i = 0; i < n; ++i)
    {
        const std::string nm = tg == 1 || tg == 7 ? a.perfNames[(size_t) i] : tg == 2 || tg == 6 ? a.patchNames[(size_t) i] : tg == 3 || tg == 5 ? a.partials[(size_t) i].name : a.samples[(size_t) i].name;
        double sec = 0;
        if (tg <= 4) { std::vector<int> pf, pa, pt, sm; collectItems (a, tg, { i }, pf, pa, pt, sm); for (int x : sm) sec += a.samples[(size_t) x].sec; }
        out.push_back ({ nm, sec });
    }
    return out;
}

void applyParams (DiskVolume& d, const DiskVolume& s, int tg)
{
    auto same = [] (const std::string& x, const std::string& y) { return trimName (x) == trimName (y); };
    if (tg == 5)
        for (const auto& p : s.partials)
        {
            int e = -1; for (int i = 0; i < (int) d.partials.size(); ++i) if (same (d.partials[(size_t) i].name, p.name)) { e = i; break; }
            if (e >= 0) { auto q = p; for (int k = 0; k < 4; ++k) q.smp[k] = d.partials[(size_t) e].smp[k]; d.partials[(size_t) e] = q; }
            else { auto q = p; for (int k = 0; k < 4; ++k) q.smp[k] = -1; d.partials.push_back (q); ++d.nPartial; }
        }
    if (tg == 6)
        for (size_t j = 0; j < s.patchNames.size(); ++j)
        {
            d.patchPc.resize (d.patchKey.size(), 0); d.patchInfo.resize (d.patchKey.size());
            int e = -1; for (int i = 0; i < (int) std::min (d.patchNames.size(), d.patchKey.size()); ++i) if (same (d.patchNames[(size_t) i], s.patchNames[j])) { e = i; break; }
            const auto pi = j < s.patchInfo.size() ? s.patchInfo[j] : DiskVolume::PatchInfo(); const int pc = j < s.patchPc.size() ? s.patchPc[j] : 0;
            if (e >= 0) { d.patchInfo[(size_t) e] = pi; d.patchPc[(size_t) e] = pc; }
            else { std::array<int16_t, 88> k; k.fill (-1); d.patchKey.push_back (k); d.patchNames.push_back (s.patchNames[j]); d.patchInfo.push_back (pi); d.patchPc.push_back (pc); ++d.nPatch; }
        }
    if (tg == 7)
        for (size_t j = 0; j < s.perfMaps.size() && j < s.perfNames.size(); ++j)
        {
            int e = -1; for (int i = 0; i < (int) std::min (d.perfNames.size(), d.perfMaps.size()); ++i) if (same (d.perfNames[(size_t) i], s.perfNames[j])) { e = i; break; }
            auto m = s.perfMaps[j];
            if (e >= 0) { for (int q = 0; q < 16; ++q) m.patch[q] = d.perfMaps[(size_t) e].patch[q]; d.perfMaps[(size_t) e] = m; }
            else { for (int q = 0; q < 16; ++q) m.patch[q] = -1; d.perfMaps.push_back (m); d.perfNames.push_back (s.perfNames[j]); ++d.nPerf; }
        }
}
}
