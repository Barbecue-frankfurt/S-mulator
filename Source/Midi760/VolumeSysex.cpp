#include "VolumeSysex.h"
#include <algorithm>
#include <cstring>

namespace s760::sx
{
Bytes toWire (const uint8_t* p, size_t n) { return packBytes (p, n); }
Bytes fromWire (const Bytes& w) { return unpackBytes (w.data(), w.size()); }
size_t diskRecordSize (const Area& a) { return a.recSize / 2; }
size_t diskRecordOffset (const Area& a, int n)
{
    if (a.base == kPerformance.base) return 0x4e00 + (size_t) n * 0x100;
    if (a.base == kPatch.base)       return 0x8e00 + (size_t) n * 0x100;
    if (a.base == kPartial.base)     return 0x10e00 + (size_t) n * 0x80;
    if (a.base == kSample.base)      return 0x18e00 + (size_t) (n / 10) * 0x200 + (size_t) (n % 10) * 0x30;
    return 0x180;                                                                    // volume name list
}

static void put24 (std::vector<uint8_t>& d, size_t o, long v) { d[o + 1] = (uint8_t) (v & 255); d[o + 2] = (uint8_t) ((v >> 8) & 255); d[o + 3] = (uint8_t) ((v >> 16) & 255); }   // byte 0 = fraction, kept

std::vector<uint8_t> imageWithEdits (const Floppy& f, const DiskVolume& mem)
{
    std::vector<uint8_t> b = f.bytes;
    if (f.volumes.empty()) return b;
    DiskVolume t = mem; t.partials.resize (f.volumes[0].partials.size());
    patchPartials (t, b); patchCommon (t, b, f.volumes[0].patchInfo.size());
    for (size_t n = 0; n < mem.samples.size() && n < 512; ++n)
    {
        const size_t o = diskRecordOffset (kSample, (int) n); if (o + 0x30 > b.size()) break;
        const auto& m = mem.samples[n];
        put24 (b, o + 0x10, m.startW); put24 (b, o + 0x14, m.susS); put24 (b, o + 0x18, m.susE); put24 (b, o + 0x1c, m.relS); if (m.relE >= 0) put24 (b, o + 0x20, m.relE);
        b[o + 0x24] = (uint8_t) m.loopMode; b[o + 0x2d] = (uint8_t) m.key; b[o + 0x2c] = (uint8_t) ((b[o + 0x2c] & 0xf0) | (m.fcode & 15));
    }
    return b;
}

static bool printableName (const Bytes& rec)                                         // 16 chars, not blank, printable
{
    if (rec.size() < 32) return false;
    const Bytes n = fromWire (Bytes (rec.begin(), rec.begin() + 32)); bool any = false;
    for (auto c : n) { if (c != 0 && c < 32) return false; if (c > 32) any = true; }
    return any;
}

static bool readArea (Session& s, const Area& a, int maxN, int chunk, std::vector<Bytes>& out, std::string& err)
{
    out.clear();
    for (int i = 0; i < maxN; i += chunk)
    {
        const int n = std::min (chunk, maxN - i); Bytes all;
        if (! s.read (recAddr (a, i), (uint32_t) n * a.recSize, all, err)) return false;
        for (int k = 0; k < n; ++k)
        {
            Bytes r (all.begin() + (size_t) k * a.recSize, all.begin() + (size_t) (k + 1) * a.recSize);
            if (! printableName (r)) return true;                                    // first empty record ends the list
            out.push_back (r);
        }
    }
    return true;
}

bool pullVolume (Session& s, Floppy& out, const VolumeOptions& o, std::string& err)
{
    std::vector<uint8_t> img (0x168000, 0);
    img[4] = 'S'; img[5] = '7'; img[6] = '6'; img[7] = '0';
    const char* label = "S-760 SysEx pull"; std::memcpy (&img[0x20], label, std::strlen (label));
    Bytes vol; if (! s.read (kVolume.base, kVolume.recSize, vol, err)) return false;
    const Bytes vn = fromWire (vol); std::memcpy (&img[0x180], vn.data(), std::min<size_t> (16, vn.size()));
    struct Job { const Area* a; int max; size_t countAt; };
    const Job jobs[] = { { &kPerformance, o.maxPerf, 0x108 }, { &kPatch, o.maxPatch, 0x10a }, { &kPartial, o.maxPartial, 0x10c }, { &kSample, o.maxSample, 0x10e } };
    for (auto& j : jobs)
    {
        std::vector<Bytes> recs; if (! readArea (s, *j.a, j.max, o.chunk, recs, err)) return false;
        for (size_t i = 0; i < recs.size(); ++i)
        {
            const Bytes d = fromWire (recs[i]); const size_t at = diskRecordOffset (*j.a, (int) i);
            if (at + d.size() <= img.size()) std::copy (d.begin(), d.end(), img.begin() + (std::ptrdiff_t) at);
        }
        img[j.countAt] = (uint8_t) (recs.size() & 255); img[j.countAt + 1] = (uint8_t) (recs.size() >> 8);
    }
    if (! parseFloppy ("S-760 (MIDI)", img, out)) { err = out.error; return false; }
    return true;
}

bool pushVolume (Session& s, const std::vector<uint8_t>& img, const VolumeOptions&, std::string& err)
{
    if (img.size() < 0x19000 + 0x30) { err = "not a sound disk image"; return false; }
    auto cnt = [&] (size_t at) { return (int) (img[at] | (img[at + 1] << 8)); };
    const Bytes vn = toWire (&img[0x180], 16); if (! s.write (kVolume.base, vn, err)) return false;
    struct Job { const Area* a; int n; };
    const Job jobs[] = { { &kPerformance, std::min (64, cnt (0x108)) }, { &kPatch, std::min (128, cnt (0x10a)) }, { &kPartial, std::min (255, cnt (0x10c)) }, { &kSample, std::min (512, cnt (0x10e)) } };
    for (auto& j : jobs)
        for (int i = 0; i < j.n; ++i)
        {
            const size_t at = diskRecordOffset (*j.a, i), n = diskRecordSize (*j.a); if (at + n > img.size()) break;
            if (! s.writeRecord (*j.a, i, toWire (&img[at], n), err)) return false;
            s.sleepMs (5);
        }
    return true;
}

bool pullWave (Session& s, int index, DiskVolume::Smp& sm, std::string& err, int first)
{
    sds::Header h; std::vector<int16_t> w; if (! s.requestSample (index + first, h, w, err)) return false;
    sm.pcm = w; sm.words = (long) w.size(); sm.blocks = (int) ((w.size() + 4607) / 4608); sm.complete = true; sm.haveBlocks = sm.blocks;
    if (h.periodNs > 0) { const double hz = 1e9 / h.periodNs; static const double kHz[8] = { 48000, 44100, 24000, 22050, 30000, 15000, 32000, 16000 }; int best = 0; for (int c = 1; c < 8; ++c) if (std::abs (kHz[c] - hz) < std::abs (kHz[best] - hz)) best = c; sm.fcode = best; }
    sm.susS = (long) h.susStart; sm.susE = (long) h.susEnd; sm.sec = (double) w.size() / (h.periodNs ? 1e9 / h.periodNs : 44100.0);
    sm.loopMode = h.loopType == 1 ? 1 : h.loopType == 0 ? 0 : 2;
    return true;
}

bool pushWave (Session& s, int index, const DiskVolume::Smp& sm, std::string& err, int first)
{
    static const double kHz[8] = { 48000, 44100, 24000, 22050, 30000, 15000, 32000, 16000 };
    sds::Header h; h.periodNs = sds::periodFromRate (kHz[sm.fcode & 7]); h.susStart = (uint32_t) sm.susS; h.susEnd = (uint32_t) sm.susE; h.loopType = sm.loopMode == 1 ? 1 : sm.loopMode == 0 ? 0 : 0x7f;
    return s.sendSample (index + first, h, sm.pcm, err);
}

std::vector<LiveSync::Write> LiveSync::diff (const std::vector<uint8_t>& cur, size_t maxBytes)
{
    std::vector<Write> out;
    if (cur.size() < 0x19000 + 0x30) { reset(); return out; }
    if (! primed || last.size() != cur.size() || std::memcmp (&last[0x180], &cur[0x180], 16) != 0) { last = cur; primed = true; return out; }       // new baseline (first image, other disk / volume)
    auto cnt = [&] (size_t at) { return (int) (cur[at] | (cur[at + 1] << 8)); };
    struct Job { const Area* a; int n; };
    const Job jobs[] = { { &kPerformance, std::min (64, cnt (0x108)) }, { &kPatch, std::min (128, cnt (0x10a)) }, { &kPartial, std::min (255, cnt (0x10c)) }, { &kSample, std::min (512, cnt (0x10e)) } };
    size_t total = 0;
    for (auto& j : jobs)
        for (int i = 0; i < j.n; ++i)
        {
            const size_t at = diskRecordOffset (*j.a, i), n = diskRecordSize (*j.a); if (at + n > cur.size()) break;
            size_t lo = n, hi = 0;
            for (size_t k = 0; k < n; ++k) if (cur[at + k] != last[at + k]) { lo = std::min (lo, k); hi = k; }
            if (lo >= n) continue;
            total += hi - lo + 1;
            for (size_t s = lo; s <= hi; s += 128)                                    // 128 disk bytes = 256 wire bytes (DT1 limit)
            {
                const size_t e = std::min (hi + 1, s + 128);
                out.push_back ({ recAddr (*j.a, i) + (uint32_t) (2 * s), toWire (&cur[at + s], e - s) });
            }
        }
    if (total > maxBytes) { out.clear(); last = cur; return out; }                    // far too much for a parameter edit: another disk was loaded
    if (! out.empty()) last = cur;
    return out;
}
}
