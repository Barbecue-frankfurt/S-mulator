// Volume pull / push over a simulated S-760 (memory = the records of the demo disk L701_1.OUT as the unit would hold them)
#include "../Source/Midi760/VolumeSysex.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace s760; using namespace s760::sx;
static int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); ++fails; } } while (0)

struct Unit
{
    Session* host = nullptr; int dev = 0; std::map<uint32_t, uint8_t> mem;
    void out (const Bytes& m) { host->receive (m.data(), m.size()); }
    void in (const uint8_t* p, size_t n)
    {
        Message m; if (! parse (p, n, m) || m.dev != dev) return;
        if (m.cmd == RQ1) for (uint32_t a = m.addr; a < m.addr + m.size; a += kMaxData) { Bytes d; for (uint32_t i = a; i < std::min (a + kMaxData, m.addr + m.size); ++i) { auto it = mem.find (i); d.push_back (it == mem.end() ? 0 : it->second); } out (buildDT1 (dev, a, d.data(), d.size())); }
        else if (m.cmd == DT1) for (size_t i = 0; i < m.data.size(); ++i) mem[m.addr + (uint32_t) i] = m.data[i];
    }
    void load (const std::vector<uint8_t>& img)
    {
        auto cnt = [&] (size_t at) { return (int) (img[at] | (img[at + 1] << 8)); };
        const Bytes vn = toWire (&img[0x180], 16); for (size_t i = 0; i < vn.size(); ++i) mem[kVolume.base + (uint32_t) i] = vn[i];
        const struct { const Area* a; int n; } j[] = { { &kPerformance, cnt (0x108) }, { &kPatch, cnt (0x10a) }, { &kPartial, cnt (0x10c) }, { &kSample, cnt (0x10e) } };
        for (auto& e : j) for (int i = 0; i < e.n; ++i) { const Bytes w = toWire (&img[diskRecordOffset (*e.a, i)], diskRecordSize (*e.a)); for (size_t k = 0; k < w.size(); ++k) mem[recAddr (*e.a, i) + (uint32_t) k] = w[k]; }
    }
};

int main()
{
    std::ifstream f (std::string (SRC_DIR) + "/Docs/Testdisketten/L701_1.OUT", std::ios::binary);
    std::vector<uint8_t> img ((std::istreambuf_iterator<char> (f)), std::istreambuf_iterator<char>());
    Floppy src; CHECK (parseFloppy ("L701_1.OUT", img, src)); CHECK (! src.volumes.empty());
    const auto& v0 = src.volumes[0];
    Session s; Unit u; u.host = &s; s.gapMs = 0; s.sleepFn = [] (int) {}; s.timeoutMs = 300; s.send = [&] (const uint8_t* p, size_t n) { u.in (p, n); };
    u.load (img);
    std::string err; Floppy got;
    VolumeOptions o; o.chunk = 8;
    CHECK (pullVolume (s, got, o, err)); if (! err.empty()) std::printf ("err: %s\n", err.c_str());
    CHECK (! got.volumes.empty());
    if (! got.volumes.empty())
    {
        const auto& g = got.volumes[0];
        std::printf ("pulled: perf %d patch %d partial %d sample %d  volume %s:%s\n", g.nPerf, g.nPatch, g.nPartial, g.nSample, g.id.c_str(), g.name.c_str());
        CHECK (g.id == v0.id && g.name == v0.name); CHECK (g.nPerf == v0.nPerf && g.nPatch == v0.nPatch && g.nPartial == v0.nPartial && g.nSample == v0.nSample);
        CHECK (g.perfNames == v0.perfNames); CHECK (g.patchNames == v0.patchNames);
        bool same = g.samples.size() == v0.samples.size();
        for (size_t i = 0; same && i < g.samples.size(); ++i) { const auto &a = g.samples[i], &b = v0.samples[i]; same = a.name == b.name && a.fcode == b.fcode && a.key == b.key && a.loopMode == b.loopMode && a.blocks == b.blocks && a.susS == b.susS && a.susE == b.susE && a.relS == b.relS && a.relE == b.relE && a.startW == b.startW; }
        CHECK (same);
        bool sp = g.partials.size() == v0.partials.size();
        for (size_t i = 0; sp && i < g.partials.size(); ++i) { const auto &a = g.partials[i], &b = v0.partials[i]; sp = a.name == b.name && a.level == b.level && a.tvfCut == b.tvfCut && a.tvaL[1] == b.tvaL[1]; for (int k = 0; k < 4; ++k) sp = sp && a.smp[k] == b.smp[k] && a.velLo[k] == b.velLo[k] && a.slotLevel[k] == b.slotLevel[k]; }
        CHECK (sp); CHECK (g.patchKey == v0.patchKey); CHECK (g.perfMaps.size() == v0.perfMaps.size());
    }
    // push: an edited image goes to a second unit; its records must equal the image records
    std::vector<uint8_t> edit = img; edit[diskRecordOffset (kSample, 1) + 0x2d] = 61; edit[diskRecordOffset (kPatch, 0) + 0x20] = 77;
    Session s2; Unit u2; u2.host = &s2; s2.gapMs = 0; s2.sleepFn = [] (int) {}; s2.send = [&] (const uint8_t* p, size_t n) { u2.in (p, n); };
    CHECK (pushVolume (s2, edit, o, err));
    { Bytes r; CHECK (s2.readRecord (kSample, 1, r, err)); CHECK (get8 (r, 0x2d * 2) == 61); CHECK (get8 (r, 0x2d * 2) != get8 (toWire (&img[diskRecordOffset (kSample, 1)], 0x30), 0x2d * 2)); }
    { Bytes r; CHECK (s2.readRecord (kPatch, 0, r, err)); CHECK (get8 (r, 0x20 * 2) == 77); }
    { Bytes r; CHECK (s2.readRecord (kPerformance, 0, r, err)); CHECK (fromWire (r) == Bytes (img.begin() + (long) diskRecordOffset (kPerformance, 0), img.begin() + (long) diskRecordOffset (kPerformance, 0) + 0x100)); }
    CHECK (s2.read (recAddr (kPartial, 255), 4, *new Bytes, err)); { Bytes r; s2.read (recAddr (kPartial, 255), 4, r, err); CHECK (r == Bytes (4, 0)); }   // 256th partial not written
    // live sync: only changed bytes go out, as DT1 writes at the wire address of the record
    {
        LiveSync ls; CHECK (ls.diff (img).empty());                                // first image = baseline
        CHECK (ls.diff (img).empty());                                             // no change, no write
        auto w = ls.diff (edit); CHECK (w.size() == 2);
        Session s3; Unit u3; u3.host = &s3; s3.gapMs = 0; s3.sleepFn = [] (int) {}; s3.send = [&] (const uint8_t* p, size_t n) { u3.in (p, n); };
        bool wok = true; for (auto& x : w) wok = wok && s3.write (x.addr, x.data, err); CHECK (wok);
        { Bytes r; CHECK (s3.readRecord (kSample, 1, r, err)); CHECK (get8 (r, 0x2d * 2) == 61); }
        { Bytes r; CHECK (s3.readRecord (kPatch, 0, r, err)); CHECK (get8 (r, 0x20 * 2) == 77); }
        CHECK (ls.diff (edit).empty());                                            // sent: nothing more
        std::vector<uint8_t> other = edit; other[0x180] ^= 1; CHECK (ls.diff (other).empty());   // another volume name = new baseline, nothing sent
    }
    // layout: record sizes
    CHECK (diskRecordSize (kSample) == 0x30 && diskRecordSize (kPartial) == 0x80 && diskRecordSize (kPatch) == 0x100 && diskRecordSize (kPerformance) == 0x100);
    std::printf (fails ? "volume760: FAILED %d\n" : "volume760: all checks passed\n", fails);
    return fails ? 1 : 0;
}
