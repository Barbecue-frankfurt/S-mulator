#include "AkaiDisk.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

namespace s760
{
namespace
{
constexpr uint64_t kBlk = 8192;                  // AKAI_BLOCK_SIZE
constexpr int kVolOff = 0xca, kVolSize = 16, kVolMax = 100, kFatOff = 0x70a, kFileSize = 24;
inline int u16 (const uint8_t* p) { return p[0] | (p[1] << 8); }
inline long u24 (const uint8_t* p) { return (long) p[0] | ((long) p[1] << 8) | ((long) p[2] << 16); }
inline long u32 (const uint8_t* p) { return (long) ((uint32_t) p[0] | ((uint32_t) p[1] << 8) | ((uint32_t) p[2] << 16) | ((uint32_t) p[3] << 24)); }
inline int s8 (uint8_t v) { return (int8_t) v; }
std::string pad (std::string s, size_t n) { s.resize (n, ' '); return s; }
}

std::string AkaiDisk::akaiName (const uint8_t* p, int n)
{
    std::string s;
    for (int i = 0; i < n; ++i)
    {
        const int c = p[i];
        s += c <= 9 ? (char) ('0' + c) : c == 10 ? ' ' : c <= 36 ? (char) ('A' + c - 11) : c == 37 ? '#' : c == 38 ? '+' : c == 39 ? '-' : c == 40 ? '.' : ' ';   // 37-40: akaiutil table
    }
    while (! s.empty() && s.back() == ' ') s.pop_back();
    return s;
}

bool AkaiDisk::open (Reader r, uint64_t bytes)
{
    read = std::move (r); size = bytes; parts.clear();
    if (! read || size < kBlk) return false;
    uint64_t off = 0;
    for (int p = 0; p < 9 && off + kBlk <= size; ++p)
    {
        uint8_t h[2]; if (! read (off, 2, h)) break;
        const int sz = u16 (h);
        if (sz == 0 || sz == 0x8000 || sz == 0x0fff || sz == 0xffff || sz >= 30720) break;          // end marks (libgig)
        Partition pa; pa.offset = off; pa.blocks = sz;
        uint8_t t[kVolMax * kVolSize];
        if (! read (off + kVolOff, sizeof t, t)) break;
        for (int i = 0; i < kVolMax; ++i)
        {
            const uint8_t* e = t + i * kVolSize; const int ty = u16 (e + 12);
            if (ty != 1 && ty != 3) continue;                                                        // 0 = inactive, 1 = S1000, 3 = S3000
            Volume v; v.name = akaiName (e); v.type = ty; v.start = u16 (e + 14);
            if (v.start > 0 && v.start < sz) pa.vols.push_back (v);
        }
        parts.push_back (std::move (pa));
        off += kBlk * (uint64_t) sz;
    }
    bool any = false; for (const auto& p : parts) if (! p.vols.empty()) any = true;
    if (! any) parts.clear();
    return any;
}

bool AkaiDisk::listFiles (int part, int vol)
{
    if (part < 0 || part >= (int) parts.size() || vol < 0 || vol >= (int) parts[(size_t) part].vols.size()) return false;
    auto& pa = parts[(size_t) part]; auto& v = pa.vols[(size_t) vol];
    if (v.read) return true;
    v.read = true; v.files.clear();
    const int n = v.type == 3 ? 509 : 125;                                                            // AKAI_MAX_FILE_ENTRIES_S3000 / _S1000
    for (int pos = 0; pos < n; ++pos)
    {
        uint64_t at;
        if (pos < 341) at = pa.offset + (uint64_t) v.start * kBlk + (uint64_t) pos * kFileSize;
        else                                                                                         // S3000: the directory goes on in the next block of the FAT chain
        {
            uint8_t f[2]; if (! read (pa.offset + kFatOff + (uint64_t) v.start * 2, 2, f)) break;
            const int nb = u16 (f); if (nb == 0 || nb >= pa.blocks) break;
            at = pa.offset + (uint64_t) nb * kBlk + (uint64_t) (pos - 341) * kFileSize;
        }
        uint8_t e[kFileSize]; if (! read (at, kFileSize, e)) break;
        const int ty = e[16] & 0x7f;
        if (ty != 'p' && ty != 's') continue;
        File fl; fl.name = akaiName (e); fl.type = ty; fl.size = u24 (e + 17); fl.start = u16 (e + 20);
        if (fl.size > 0 && fl.start > 0 && fl.start < pa.blocks) v.files.push_back (fl);
    }
    return true;
}

bool AkaiDisk::readFile (int part, const File& f, std::vector<uint8_t>& out) const
{
    out.clear();
    if (part < 0 || part >= (int) parts.size()) return false;
    const auto& pa = parts[(size_t) part];
    long rem = f.size; int b = f.start;
    out.reserve ((size_t) rem);
    while (rem > 0)
    {
        if (b <= 0 || b >= pa.blocks) return false;
        const size_t n = (size_t) std::min<long> (rem, (long) kBlk);
        const size_t o = out.size(); out.resize (o + n);
        if (! read (pa.offset + (uint64_t) b * kBlk, n, out.data() + o)) return false;
        rem -= (long) n;
        if (rem <= 0) break;
        uint8_t nx[2]; if (! read (pa.offset + kFatOff + (uint64_t) b * 2, 2, nx)) return false;
        b = u16 (nx);
        if (b & 0xc000) return false;                                                                 // reserved / end mark before the end of the file
    }
    return true;
}

int AkaiDisk::convertPrograms (int part, int vol, const std::vector<int>& fileIdx, DiskVolume& out, std::string& err)
{
    if (! listFiles (part, vol)) { err = "No Data"; return 0; }
    const auto& v = parts[(size_t) part].vols[(size_t) vol];
    const size_t hdr = v.type == 3 ? 192 : 150;                                                        // S3000 / S1000 record size
    static const double kHz[8] = { 48000, 44100, 24000, 22050, 30000, 15000, 32000, 16000 };            // S-760 frequency codes
    std::map<std::string, int> smpIdx;                                                                 // Akai sample name -> index in out.samples
    std::map<int, int> smpTune;                                                                        // sample index -> its own tuning offset (cents)
    auto tune88 = [] (uint8_t frac, uint8_t semi) { return (int) std::lround ((int16_t) (uint16_t) ((semi << 8) | frac) * 100.0 / 256.0); };   // Akai tuning: signed 8.8 fixed point semitones (checked on Kid Nepro: -7 / 85 = -6.67)
    auto loadSample = [&] (const std::string& nm) -> int
    {
        if (nm.empty()) return -1;
        const auto it = smpIdx.find (nm); if (it != smpIdx.end()) return it->second;
        smpIdx[nm] = -1;
        const File* f = nullptr; for (const auto& x : v.files) if (x.type == 's' && x.name == nm) { f = &x; break; }
        std::vector<uint8_t> d; if (! f || ! readFile (part, *f, d) || d.size() < hdr || d[0] != 3) return -1;
        const uint8_t* h = d.data();
        long words = std::min<long> (u32 (h + 26), (long) ((d.size() - hdr) / 2));
        if (words < 2) return -1;
        int rate = u16 (h + 138); if (rate < 4000 || rate > 50000) rate = h[1] ? 44100 : 22050;
        std::vector<int16_t> pcm ((size_t) words);
        for (long i = 0; i < words; ++i) pcm[(size_t) i] = (int16_t) (h[hdr + 2 * i] | (h[hdr + 2 * i + 1] << 8));     // signed 16 bit (libgig)
        int fc = 1; double best = 1e9;
        for (int k = 0; k < 8; ++k) { const double dd = std::fabs (std::log (kHz[k] / rate)); if (dd < best) { best = dd; fc = k; } }
        const double ratio = kHz[fc] / rate;                                                           // GUESS: a rate the S-760 lacks is resampled to the nearest one (pitch kept)
        long loopAt = u32 (h + 38), loopLen = u32 (h + 44); const int lmode = h[19], nLoops = h[16];
        long startM = u32 (h + 30);
        if (std::fabs (ratio - 1.0) > 1e-4)
        {
            const long n1 = std::max (2L, (long) std::llround (words * ratio)); std::vector<int16_t> r ((size_t) n1);
            for (long i = 0; i < n1; ++i) { const double p = i / ratio; const long a = std::min<long> ((long) p, words - 1), b = std::min<long> (a + 1, words - 1); const double fr = p - (double) a;
                                            r[(size_t) i] = (int16_t) std::lround (pcm[(size_t) a] + (pcm[(size_t) b] - pcm[(size_t) a]) * fr); }
            pcm.swap (r); loopAt = std::llround (loopAt * ratio); loopLen = std::llround (loopLen * ratio); startM = std::llround (startM * ratio); words = n1;
        }
        DiskVolume::Smp sm;
        sm.name = pad (nm, 16); sm.key = std::max (0, std::min (127, (int) h[2])); sm.fcode = fc;
        sm.words = words; sm.pcm = std::move (pcm); sm.blocks = (int) ((words + kBlockWords - 1) / kBlockWords); sm.haveBlocks = sm.blocks; sm.complete = true;
        sm.sec = (double) words / kHz[fc]; sm.startW = std::max (0L, std::min (words - 1, startM));
        const bool loop = nLoops > 0 && (lmode == 0 || lmode == 1) && loopLen > 0 && loopAt > 0 && loopAt < words;   // loop modes: 0 in release, 1 until release, 2 none, 3 play to end
        if (loop) { sm.loopMode = lmode == 0 ? 1 : 0; sm.susE = loopAt; sm.susS = std::max (0L, loopAt - loopLen); sm.relS = sm.susS; sm.relE = sm.susE; }   // GUESS: "in release" = Fwd+R, "until release" = Forward
        else { sm.loopMode = 2; sm.susS = 0; sm.susE = std::max (0L, words - 15); sm.relS = std::max (0L, words - 5); sm.relE = -1; }       // One Shot (ends like the other converted samples)
        sm.loopStartW = sm.susS; sm.loopEndW = sm.susE;
        out.samples.push_back (std::move (sm)); out.usedSec += (double) words / 44100.0;
        const int idx = (int) out.samples.size() - 1; smpIdx[nm] = idx; smpTune[idx] = tune88 (h[20], h[21]);
        return idx;
    };
    int done = 0;
    for (int fi : fileIdx)
    {
        if (fi < 0 || fi >= (int) v.files.size() || v.files[(size_t) fi].type != 'p') continue;
        std::vector<uint8_t> d; if (! readFile (part, v.files[(size_t) fi], d) || d.size() < hdr || d[0] != 1) continue;
        const std::string pname = akaiName (d.data() + 3);
        const int nKg = d[42];
        std::array<int16_t, 88> keys; keys.fill (-1);
        for (int k = 0; k < nKg; ++k)
        {
            const size_t o = hdr * (size_t) (k + 1); if (o + hdr > d.size()) break;
            const uint8_t* g = d.data() + o; if (g[0] != 2) break;
            DiskVolume::Partial pa;
            char nm[8]; std::snprintf (nm, sizeof nm, " %02d", k + 1);
            pa.name = pad (pad (pname, 12) + nm, 16);                                                 // GUESS: program name + keygroup number
            for (int z = 0; z < 4; ++z)
            {
                const uint8_t* zn = g + 34 + 24 * z;
                pa.smp[z] = loadSample (akaiName (zn));
                pa.velLo[z] = std::max (1, std::min (127, (int) zn[12])); pa.velHi[z] = std::max (pa.velLo[z], std::min (127, (int) zn[13] ? (int) zn[13] : 127));
                {   // pitch = key - root + keygroup tune + zone tune + sample tune (the S-760 slot follows the key with K.F 8 = normal)
                    int c = tune88 (g[5], g[6]) + tune88 (zn[14], zn[15]) + (pa.smp[z] >= 0 ? smpTune[pa.smp[z]] : 0);
                    int co = (int) std::lround (c / 100.0), fi = c - co * 100;
                    co = std::max (-48, std::min (48, co)); fi = std::max (-50, std::min (50, fi));
                    pa.tune[z] = co * 100 + fi;
                }
                pa.slotLevel[z] = std::max (0, std::min (127, 127 + s8 (zn[16]) * 2));                 // loudness +-50 (GUESS scale)
                pa.slotPan[z] = std::max (-32, std::min (32, s8 (zn[18]) * 32 / 50));                 // pan +-50 -> +-32
            }
            auto sc = [] (int x) { return std::max (0, std::min (127, x * 127 / 99)); };              // Akai 0-99 -> 0-127 (GUESS)
            pa.tvaT[0] = sc (g[12]); pa.tvaT[1] = sc (g[13]); pa.tvaT[2] = 0; pa.tvaT[3] = sc (g[15]);
            pa.tvaL[1] = 127; pa.tvaL[2] = sc (g[14]); pa.tvaL[3] = sc (g[14]); pa.tvaL[0] = 0;
            pa.tvaCurve = 2; pa.tvfCurve = 2;
            const int pi = (int) out.partials.size(); out.partials.push_back (pa);
            const int lo = std::max (21, (int) g[3]), hi = std::min (108, (int) g[4]);
            for (int n = lo; n <= hi; ++n) if (keys[(size_t) (n - 21)] < 0) keys[(size_t) (n - 21)] = (int16_t) pi;
        }
        out.patchKey.push_back (keys); out.patchNames.push_back (pad (pname, 16)); out.patchPc.push_back ((int) out.patchKey.size() - 1); out.patchInfo.push_back (DiskVolume::PatchInfo());
        ++done;
    }
    out.nPatch = (int) out.patchKey.size(); out.nPartial = (int) out.partials.size(); out.nSample = (int) out.samples.size();
    if (done == 0) err = "     No Data";
    return done;
}
}
