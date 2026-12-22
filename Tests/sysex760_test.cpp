// S-760 SysEx layer test with a small fake S-760 (memory map, one way + handshake, panel keys, sample dump)
#include "../Source/Midi760/Sysex760.h"
#include <cstdio>
#include <cstring>
using namespace s760::sx;
static int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); ++fails; } } while (0)

struct Fake
{
    Session* host = nullptr; int dev = 3;
    std::map<uint32_t, uint8_t> mem; std::vector<Key> keys; int loadReq = 0;
    uint32_t qAddr = 0, qEnd = 0;                                   // pending RQD
    std::vector<int16_t> smp; size_t sPos = 0; int sNo = 0; bool sendingSds = false; std::vector<int16_t> rx; uint32_t rxLen = 0;
    void out (const Bytes& m) { host->receive (m.data(), m.size()); }
    void in (const uint8_t* p, size_t n)
    {
        if (p[1] == 0x7e) { sds (p, n); return; }
        Message m; if (! parse (p, n, m) || m.dev != dev) return;
        switch (m.cmd)
        {
            case RQ1: for (uint32_t a = m.addr; a < m.addr + m.size; a += kMaxData) { Bytes d; for (uint32_t i = a; i < std::min (a + kMaxData, m.addr + m.size); ++i) d.push_back (mem[i]); out (buildDT1 (dev, a, d.data(), d.size())); } break;
            case DT1:
                if (m.addr == kPanelKey) keys.push_back ((Key) ((m.data[0] << 8) | m.data[1]));
                else if (m.addr == kSampleLoadReq) { if (m.data == Bytes { 2, 0, 0, 0 }) ++loadReq; }
                else for (size_t i = 0; i < m.data.size(); ++i) mem[m.addr + (uint32_t) i] = m.data[i];
                break;
            case WSD: out (buildSimple (dev, ACK)); break;
            case DAT: for (size_t i = 0; i < m.data.size(); ++i) mem[m.addr + (uint32_t) i] = m.data[i]; out (buildSimple (dev, ACK)); break;
            case EOD: out (buildSimple (dev, ACK)); break;
            case RQD: qAddr = m.addr; qEnd = m.addr + m.size; sendChunk(); break;
            case ACK: if (qAddr) sendChunk(); break;
        }
    }
    void sendChunk()
    {
        if (qAddr >= qEnd) { qAddr = 0; out (buildSimple (dev, EOD)); return; }
        const uint32_t n = std::min (kMaxData, qEnd - qAddr); Bytes d; for (uint32_t i = 0; i < n; ++i) d.push_back (mem[qAddr + i]);
        const uint32_t a = qAddr; qAddr += n; out (buildDAT (dev, a, d.data(), d.size()));
    }
    void sds (const uint8_t* p, size_t n)
    {
        if (n >= 4 && p[3] == sds::IdRequest) { sNo = p[4] | (p[5] << 7); sds::Header h; h.ch = dev; h.sample = sNo; h.periodNs = sds::periodFromRate (30000); h.length = (uint32_t) smp.size(); out (sds::buildHeader (h)); sPos = 0; sendingSds = true; return; }
        int ch, pk; sds::Id id; sds::Header h; sds::Packet pp;
        if (sds::parseFlag (p, n, ch, id, pk) && id == sds::ACK && sendingSds) { if (sPos >= smp.size()) { sendingSds = false; return; } const size_t k = std::min<size_t> (40, smp.size() - sPos); out (sds::buildPacket (dev, pk + (sPos ? 1 : 0), smp.data() + sPos, k)); sPos += k; return; }
        if (sds::parseHeader (p, n, h)) { rx.clear(); rxLen = h.length; out (sds::buildFlag (dev, sds::ACK, 0)); return; }
        if (sds::parsePacket (p, n, pp)) { for (auto w : pp.words) if (rx.size() < rxLen) rx.push_back (w); out (sds::buildFlag (dev, sds::ACK, pp.number)); }
    }
};

int main()
{
    // checksum / format against the RC-760 readme (MODE 6E, ENTER 60, F6 62, S1 5F, 9 61)
    CHECK (buildKey (0, Key::Mode) == (Bytes { 0xf0, 0x41, 0x00, 0x34, 0x12, 0x01, 0x00, 0x00, 0x10, 0x00, 0x01, 0x6e, 0xf7 }));
    CHECK (buildKey (5, Key::Enter).at (11) == 0x60); CHECK (buildKey (0, Key::F6).at (11) == 0x62); CHECK (buildKey (0, Key::S1).at (11) == 0x5f); CHECK (buildKey (0, Key::N9).at (11) == 0x61);
    CHECK (buildKey (0, Key::Sample).at (11) == 0x68); CHECK (buildKey (0, Key::Up).at (11) == 0x60); CHECK (buildKey (0, Key::LcdUp).at (11) == 0x64);
    CHECK (allKeys().size() == 42); { Key k; CHECK (keyFromName ("f3", k) && k == Key::F3); CHECK (! keyFromName ("nope", k)); }

    // address map
    CHECK (encodeAddr (A (1, 2, 3, 4)) == (Bytes { 1, 2, 3, 4 })); CHECK (decodeAddr (encodeAddr (kSample.base).data()) == kSample.base);
    CHECK (kPerformance.base + kPerformance.count * kPerformance.recSize == kExtPerf.base);              // map has no holes
    CHECK (kExtPerf.base + kExtPerf.count * kExtPerf.recSize == kPatch.base);
    CHECK (kPatch.base + kPatch.count * kPatch.recSize == kPartial.base);
    CHECK (kPartial.base + kPartial.count * kPartial.recSize == kSample.base);
    CHECK (kSample.base + kSample.count * kSample.recSize == A (0, 0x0f, 0, 0));
    CHECK (kExtPartial.base + kExtPartial.count * kExtPartial.recSize == kTempArea);
    CHECK (off::Smp::Size == 96 && off::Perf::Size == 512 && off::Pat::Size == 512 && off::Par::Size == 256 && off::Eq::Size == 256);

    // messages
    { const Bytes m = buildRQ1 (2, recAddr (kPatch, 5), 512); Message o; CHECK (parse (m.data(), m.size(), o) && o.cmd == RQ1 && o.dev == 2 && o.addr == recAddr (kPatch, 5) && o.size == 512); Bytes bad = m; bad[bad.size() - 2] ^= 1; CHECK (! parse (bad.data(), bad.size(), o)); }
    { const uint8_t d[4] = { 1, 2, 3, 4 }; const Bytes m = buildDAT (1, A (0, 0x0c, 0, 0), d, 4); Message o; CHECK (parse (m.data(), m.size(), o) && o.cmd == DAT && o.data == Bytes (d, d + 4)); }
    { const Bytes m = buildSimple (7, EOD); Message o; CHECK (parse (m.data(), m.size(), o) && o.cmd == EOD && o.dev == 7); }
    { Message o; const Bytes e = { 0xf0, 0x41, 0, 0x1e, 0x12, 0xf7 }; CHECK (! parse (e.data(), e.size(), o)); }       // S-550 model id is not accepted

    // values / records
    { Bytes r; put8 (r, 0, 0xa5); CHECK (r == (Bytes { 0x0a, 0x05 })); CHECK (get8 (r, 0) == 0xa5); put8 (r, 2, 0xff); CHECK (get8 (r, 2, true) == -1);
      put16 (r, 4, 511); CHECK (get16 (r, 4) == 511); put32 (r, 8, 0x123456ab); CHECK (get32 (r, 8) == 0x123456ab);
      const Bytes n = packName ("MLT:Rc RockBSE2m"); CHECK (n.size() == 32 && unpackName (n.data()) == "MLT:Rc RockBSE2m"); }

    // fake unit
    Session s; Fake f; f.host = &s; s.deviceId = 3; s.gapMs = 0; s.sleepFn = [] (int) {}; s.timeoutMs = 200;
    s.send = [&] (const uint8_t* p, size_t n) { f.in (p, n); };
    std::string err;
    { Bytes rec (96, 0); const Bytes nm = packName ("TESTSAMPLE"); std::copy (nm.begin(), nm.end(), rec.begin()); put8 (rec, off::Smp::OrigKey, 60); put8 (rec, off::Smp::Freq, 4);
      CHECK (s.writeRecord (kSample, 7, rec, err)); Bytes back; CHECK (s.readRecord (kSample, 7, back, err)); CHECK (back == rec); CHECK (unpackName (back.data()) == "TESTSAMPLE      "); CHECK (get8 (back, off::Smp::Freq) == 4); }
    { Bytes big (1000); for (size_t i = 0; i < big.size(); ++i) big[i] = (uint8_t) (i & 15); CHECK (s.write (recAddr (kPatch, 3), big, err)); Bytes b2; CHECK (s.read (recAddr (kPatch, 3), 1000, b2, err) && b2 == big); }
    { Bytes big (700); for (size_t i = 0; i < big.size(); ++i) big[i] = (uint8_t) ((i * 7) & 15); CHECK (s.writeHandshake (recAddr (kPerformance, 1), big, err)); Bytes b2; CHECK (s.readHandshake (recAddr (kPerformance, 1), 700, b2, err) && b2 == big); }
    { CHECK (s.setValue (recAddr (kPatch, 0) + off::Pat::Level, 100, err)); Bytes b; CHECK (s.readRecord (kPatch, 0, b, err)); CHECK (get8 (b, off::Pat::Level) == 100); }
    s.pressKey (Key::Sample); s.pressKey (Key::F3); s.sampleLoad(); CHECK (f.keys.size() == 2 && f.keys[0] == Key::Sample && f.keys[1] == Key::F3 && f.loadReq == 1);
    { Bytes b; Session lost; lost.send = [] (const uint8_t*, size_t) {}; lost.timeoutMs = 30; CHECK (! lost.read (0, 4, b, err) && ! err.empty()); }          // no answer = clean error

    // sample dump
    { f.smp.clear(); for (int i = 0; i < 123; ++i) f.smp.push_back ((int16_t) ((i * 997) - 20000)); sds::Header h; std::vector<int16_t> w; CHECK (s.requestSample (9, h, w, err)); CHECK (h.sample == 9 && h.length == 123 && h.periodNs == 33333 && w == f.smp); }
    { std::vector<int16_t> w; for (int i = 0; i < 95; ++i) w.push_back ((int16_t) (i * 300 - 14000)); sds::Header h; h.periodNs = 22676; CHECK (s.sendSample (2, h, w, err)); CHECK (f.rx == w); }
    { const int16_t w[3] = { -32768, 0, 32767 }; const Bytes p = sds::buildPacket (1, 5, w, 3); CHECK (p.size() == 127); sds::Packet pk; CHECK (sds::parsePacket (p.data(), p.size(), pk) && pk.ok && pk.number == 5 && pk.words[0] == -32768 && pk.words[1] == 0 && pk.words[2] == 32767); Bytes q = p; q[10] ^= 1; CHECK (sds::parsePacket (q.data(), q.size(), pk) && ! pk.ok); }

    // channel messages
    CHECK (rpnPitchBendRange (0, 2) == (Bytes { 0xb0, 0x64, 0, 0xb0, 0x65, 0, 0xb0, 0x06, 2, 0xb0, 0x26, 0 }));
    CHECK (allNotesOff (3) == (Bytes { 0xb3, 0x7b, 0 })); CHECK (panic().size() == 16 * 9);

    std::printf (fails ? "sysex760: FAILED %d\n" : "sysex760: all checks passed\n", fails);
    return fails ? 1 : 0;
}
