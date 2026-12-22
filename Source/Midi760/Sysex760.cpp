#include "Sysex760.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <thread>

namespace s760::sx
{
Bytes encodeAddr (uint32_t v) { return { (uint8_t) ((v >> 21) & 0x7f), (uint8_t) ((v >> 14) & 0x7f), (uint8_t) ((v >> 7) & 0x7f), (uint8_t) (v & 0x7f) }; }
uint32_t decodeAddr (const uint8_t* p) { return ((uint32_t) p[0] << 21) | ((uint32_t) p[1] << 14) | ((uint32_t) p[2] << 7) | p[3]; }
uint8_t checksum (const uint8_t* p, size_t n) { unsigned s = 0; for (size_t i = 0; i < n; ++i) s += p[i]; return (uint8_t) ((128 - (s & 127)) & 127); }

static Bytes head (int dev, uint8_t cmd) { return { 0xf0, kRoland, (uint8_t) (dev & 0x1f), kModel, cmd }; }
static Bytes finish (Bytes m, size_t bodyStart) { m.push_back (checksum (m.data() + bodyStart, m.size() - bodyStart)); m.push_back (0xf7); return m; }
static Bytes withSize (int dev, uint8_t cmd, uint32_t addr, uint32_t size)
{
    Bytes m = head (dev, cmd); const Bytes a = encodeAddr (addr), s = encodeAddr (size);
    m.insert (m.end(), a.begin(), a.end()); m.insert (m.end(), s.begin(), s.end()); return finish (m, 5);
}
static Bytes withData (int dev, uint8_t cmd, uint32_t addr, const uint8_t* d, size_t n)
{
    Bytes m = head (dev, cmd); const Bytes a = encodeAddr (addr);
    m.insert (m.end(), a.begin(), a.end()); m.insert (m.end(), d, d + std::min<size_t> (n, kMaxData)); return finish (m, 5);
}
Bytes buildRQ1 (int dev, uint32_t a, uint32_t s) { return withSize (dev, RQ1, a, s); }
Bytes buildRQD (int dev, uint32_t a, uint32_t s) { return withSize (dev, RQD, a, s); }
Bytes buildWSD (int dev, uint32_t a, uint32_t s) { return withSize (dev, WSD, a, s); }
Bytes buildDT1 (int dev, uint32_t a, const uint8_t* d, size_t n) { return withData (dev, DT1, a, d, n); }
Bytes buildDAT (int dev, uint32_t a, const uint8_t* d, size_t n) { return withData (dev, DAT, a, d, n); }
Bytes buildSimple (int dev, uint8_t cmd) { Bytes m = head (dev, cmd); m.push_back (0xf7); return m; }

bool parse (const uint8_t* p, size_t n, Message& o)
{
    if (n < 6 || p[0] != 0xf0 || p[1] != kRoland || p[3] != kModel || p[n - 1] != 0xf7) return false;
    o = Message(); o.dev = p[2]; o.cmd = p[4];
    for (size_t i = 1; i + 1 < n; ++i) if (p[i] & 0x80) return false;
    if (o.cmd == ACK || o.cmd == EOD || o.cmd == ERR || o.cmd == RJC) return n == 6;
    if (n < 5 + 4 + 1 + 1 + 1) return false;
    if (checksum (p + 5, n - 7) != p[n - 2]) return false;
    o.addr = decodeAddr (p + 5);
    if (o.cmd == RQ1 || o.cmd == RQD || o.cmd == WSD) { if (n != 5 + 8 + 2) return false; o.size = decodeAddr (p + 9); return true; }
    if (o.cmd == DT1 || o.cmd == DAT) { o.data.assign (p + 9, p + n - 2); o.size = (uint32_t) o.data.size(); return true; }
    return false;
}

// ---- values ----
Bytes packBytes (const uint8_t* v, size_t n) { Bytes o; for (size_t i = 0; i < n; ++i) { o.push_back (v[i] >> 4); o.push_back (v[i] & 15); } return o; }
Bytes unpackBytes (const uint8_t* p, size_t n) { Bytes o; for (size_t i = 0; i + 1 < n; i += 2) o.push_back ((uint8_t) (((p[i] & 15) << 4) | (p[i + 1] & 15))); return o; }
Bytes packName (const std::string& s, int len)
{
    Bytes v; for (int i = 0; i < len; ++i) { const int c = i < (int) s.size() ? (uint8_t) s[(size_t) i] : ' '; v.push_back ((uint8_t) (c < 32 || c > 127 ? ' ' : c)); }
    return packBytes (v.data(), v.size());
}
std::string unpackName (const uint8_t* p, int len) { const Bytes v = unpackBytes (p, (size_t) len * 2); std::string s; for (auto c : v) s += (char) (c < 32 || c > 127 ? ' ' : c); return s; }
void put8 (Bytes& r, size_t o, int v) { if (r.size() < o + 2) r.resize (o + 2); r[o] = (uint8_t) ((v >> 4) & 15); r[o + 1] = (uint8_t) (v & 15); }
int  get8 (const Bytes& r, size_t o, bool sign) { if (r.size() < o + 2) return 0; const int v = ((r[o] & 15) << 4) | (r[o + 1] & 15); return sign && v > 127 ? v - 256 : v; }
void put16 (Bytes& r, size_t o, int v) { if (r.size() < o + 4) r.resize (o + 4); for (int i = 0; i < 4; ++i) r[o + (size_t) i] = (uint8_t) ((v >> (12 - 4 * i)) & 15); }
int  get16 (const Bytes& r, size_t o) { if (r.size() < o + 4) return 0; int v = 0; for (int i = 0; i < 4; ++i) v = (v << 4) | (r[o + (size_t) i] & 15); return v; }
void put32 (Bytes& r, size_t o, uint32_t v) { if (r.size() < o + 8) r.resize (o + 8); for (int i = 0; i < 8; ++i) r[o + (size_t) i] = (uint8_t) ((v >> (28 - 4 * i)) & 15); }
uint32_t get32 (const Bytes& r, size_t o) { if (r.size() < o + 8) return 0; uint32_t v = 0; for (int i = 0; i < 8; ++i) v = (v << 4) | (r[o + (size_t) i] & 15); return v; }

// ---- keys ----
namespace { struct KN { Key k; const char* n; }; const KN kKeys[] = {
    { Key::Mode, "MODE" }, { Key::Performance, "PERFORMANCE" }, { Key::System, "SYSTEM" }, { Key::Patch, "PATCH" }, { Key::Partial, "PARTIAL" }, { Key::Sample, "SAMPLE" }, { Key::Disk, "DISK" },
    { Key::Mark, "MARK" }, { Key::Command, "COMMAND" }, { Key::Jump, "JUMP" }, { Key::Exit, "EXIT" }, { Key::F1, "F1" }, { Key::F2, "F2" }, { Key::F3, "F3" }, { Key::F4, "F4" }, { Key::F5, "F5" }, { Key::F6, "F6" },
    { Key::Home, "HOME" }, { Key::Menu, "MENU" }, { Key::LcdDown, "LCD_DOWN" }, { Key::LcdLeft, "LCD_LEFT" }, { Key::LcdRight, "LCD_RIGHT" }, { Key::LcdUp, "LCD_UP" },
    { Key::Down, "DOWN" }, { Key::Left, "LEFT" }, { Key::Right, "RIGHT" }, { Key::Up, "UP" }, { Key::S1, "S1" }, { Key::S2, "S2" }, { Key::Dec, "DEC" }, { Key::Inc, "INC" },
    { Key::N0, "0" }, { Key::N1, "1" }, { Key::N2, "2" }, { Key::N3, "3" }, { Key::N4, "4" }, { Key::N5, "5" }, { Key::N6, "6" }, { Key::N7, "7" }, { Key::N8, "8" }, { Key::N9, "9" }, { Key::Enter, "ENTER" } }; }
const std::vector<Key>& allKeys() { static const std::vector<Key> v = [] { std::vector<Key> r; for (auto& e : kKeys) r.push_back (e.k); return r; }(); return v; }
const char* keyName (Key k) { for (auto& e : kKeys) if (e.k == k) return e.n; return "?"; }
bool keyFromName (const std::string& n, Key& k)
{
    std::string u; for (auto c : n) u += (char) std::toupper ((unsigned char) c);
    for (auto& e : kKeys) if (u == e.n) { k = e.k; return true; }
    return false;
}
Bytes buildKey (int dev, Key k) { const uint8_t d[2] = { (uint8_t) ((uint16_t) k >> 8), (uint8_t) ((uint16_t) k & 0xff) }; return buildDT1 (dev, kPanelKey, d, 2); }
Bytes buildSampleLoad (int dev) { const uint8_t d[4] = { 0x02, 0, 0, 0 }; return buildDT1 (dev, kSampleLoadReq, d, 4); }

Bytes rpnPitchBendRange (int ch, int st) { const uint8_t s = (uint8_t) (0xb0 | (ch & 15)); return { s, 0x64, 0x00, s, 0x65, 0x00, s, 0x06, (uint8_t) std::min (48, std::max (0, st)), s, 0x26, 0x00 }; }
Bytes rpnMasterFineTune (int ch, int msb, int lsb) { const uint8_t s = (uint8_t) (0xb0 | (ch & 15)); return { s, 0x64, 0x01, s, 0x65, 0x00, s, 0x06, (uint8_t) (msb & 127), s, 0x26, (uint8_t) (lsb & 127) }; }
Bytes allNotesOff (int ch) { return { (uint8_t) (0xb0 | (ch & 15)), 0x7b, 0x00 }; }
Bytes panic() { Bytes o; for (int c = 0; c < 16; ++c) { const uint8_t s = (uint8_t) (0xb0 | c); for (uint8_t b : { s, (uint8_t) 0x7b, (uint8_t) 0, s, (uint8_t) 0x40, (uint8_t) 0, s, (uint8_t) 0x79, (uint8_t) 0 }) o.push_back (b); } return o; }

// ---- Sample Dump Standard ----
namespace sds
{
static Bytes sh (int ch, uint8_t id) { return { 0xf0, 0x7e, (uint8_t) (ch & 0x7f), id }; }
static void s7 (Bytes& m, int v) { m.push_back ((uint8_t) (v & 0x7f)); m.push_back ((uint8_t) ((v >> 7) & 0x7f)); }
static void s21 (Bytes& m, uint32_t v) { m.push_back ((uint8_t) (v & 0x7f)); m.push_back ((uint8_t) ((v >> 7) & 0x7f)); m.push_back ((uint8_t) ((v >> 14) & 0x7f)); }
Bytes buildRequest (int ch, int sample) { Bytes m = sh (ch, IdRequest); s7 (m, sample); m.push_back (0xf7); return m; }
Bytes buildHeader (const Header& h)
{
    Bytes m = sh (h.ch, IdHeader); s7 (m, h.sample); m.push_back ((uint8_t) h.bits); s21 (m, h.periodNs); s21 (m, h.length); s21 (m, h.susStart); s21 (m, h.susEnd); m.push_back ((uint8_t) h.loopType); m.push_back (0xf7); return m;
}
Bytes buildPacket (int ch, int number, const int16_t* w, size_t n)
{
    Bytes m = sh (ch, IdPacket); m.push_back ((uint8_t) (number & 0x7f));
    for (size_t i = 0; i < 40; ++i)                                                   // 16 bit word left justified in 3 x 7 bit: bits 15..9, 8..2, 1..0 + 5 zero bits
    {
        const uint16_t u = (uint16_t) ((i < n ? w[i] : 0) + 32768);                    // SDS words are unsigned (offset binary)
        m.push_back ((uint8_t) ((u >> 9) & 0x7f)); m.push_back ((uint8_t) ((u >> 2) & 0x7f)); m.push_back ((uint8_t) ((u & 3) << 5));
    }
    uint8_t x = 0; for (size_t i = 1; i < m.size(); ++i) x ^= m[i]; m.push_back (x & 0x7f); m.push_back (0xf7); return m;
}
Bytes buildFlag (int ch, Id id, int packet) { Bytes m = sh (ch, id); m.push_back ((uint8_t) (packet & 0x7f)); m.push_back (0xf7); return m; }
static uint32_t g21 (const uint8_t* p) { return p[0] | ((uint32_t) p[1] << 7) | ((uint32_t) p[2] << 14); }
bool parseHeader (const uint8_t* p, size_t n, struct Header& h)
{
    if (n != 21 || p[0] != 0xf0 || p[1] != 0x7e || p[3] != IdHeader || p[n - 1] != 0xf7) return false;
    h.ch = p[2]; h.sample = p[4] | (p[5] << 7); h.bits = p[6]; h.periodNs = g21 (p + 7); h.length = g21 (p + 10); h.susStart = g21 (p + 13); h.susEnd = g21 (p + 16); h.loopType = p[19]; return true;
}
bool parsePacket (const uint8_t* p, size_t n, struct Packet& pk)
{
    if (n != 127 || p[0] != 0xf0 || p[1] != 0x7e || p[3] != IdPacket || p[n - 1] != 0xf7) return false;
    uint8_t x = 0; for (size_t i = 1; i < n - 2; ++i) x ^= p[i];
    pk.ch = p[2]; pk.number = p[4]; pk.ok = (x & 0x7f) == p[n - 2]; pk.words.clear();
    for (int i = 0; i < 40; ++i) { const uint8_t* q = p + 5 + 3 * i; const int u = (q[0] << 9) | (q[1] << 2) | (q[2] >> 5); pk.words.push_back ((int16_t) (u - 32768)); }
    return true;
}
bool parseFlag (const uint8_t* p, size_t n, int& ch, Id& id, int& packet)
{
    if (n != 6 || p[0] != 0xf0 || p[1] != 0x7e || p[5] != 0xf7 || p[3] < Wait) return false;
    ch = p[2]; id = (Id) p[3]; packet = p[4]; return true;
}
}

// ---- session ----
static std::string hex (const uint8_t* p, size_t n) { std::string s; char b[4]; for (size_t i = 0; i < n && i < 24; ++i) { std::snprintf (b, sizeof b, "%02X ", p[i]); s += b; } if (n > 24) s += "..."; return s; }
void Session::sleep (int ms) { if (sleepFn) sleepFn (ms); else std::this_thread::sleep_for (std::chrono::milliseconds (ms)); }
void Session::note (const char* dir, const uint8_t* p, size_t n) { std::lock_guard<std::mutex> l (lg_); log_.push_back (std::string (dir) + " " + hex (p, n)); if (log_.size() > 200) log_.erase (log_.begin()); }
std::string Session::logText() { std::lock_guard<std::mutex> l (lg_); std::string s; for (auto& e : log_) s += e + "\n"; return s; }
void Session::tx (const Bytes& m) { note ("TX", m.data(), m.size()); if (send) send (m.data(), m.size()); }

void Session::receive (const uint8_t* p, size_t n)
{
    note ("RX", p, n);
    { std::lock_guard<std::mutex> l (m_); q_.emplace_back (p, p + n); if (q_.size() > 4000) q_.erase (q_.begin()); }
    cv_.notify_all();
}

bool Session::next (Bytes& m, int ms)
{
    std::unique_lock<std::mutex> l (m_);
    if (! cv_.wait_for (l, std::chrono::milliseconds (ms), [&] { return ! q_.empty() || abort_; }) || abort_) return false;
    m = q_.front(); q_.erase (q_.begin()); return true;
}

bool Session::waitFlag (uint8_t cmd, int ms)                                            // handshake answer: cmd ok; ERR / RJC / timeout = false
{
    Bytes m; Message o;
    while (next (m, ms)) { if (! parse (m.data(), m.size(), o) || o.dev != (deviceId & 0x1f)) continue; if (o.cmd == cmd) return true; if (o.cmd == ERR || o.cmd == RJC) return false; }
    return false;
}

bool Session::read (uint32_t addr, uint32_t size, Bytes& out, std::string& err)
{
    abort_ = false; { std::lock_guard<std::mutex> l (m_); q_.clear(); }
    out.assign (size, 0); uint32_t got = 0; std::map<uint32_t, bool> seen;
    tx (buildRQ1 (deviceId, addr, size));
    Bytes m; Message o;
    while (got < size)
    {
        if (! next (m, timeoutMs)) { err = abort_ ? "cancelled" : "no answer (Exclusive RX / device ID / MIDI in?)"; return false; }
        if (! parse (m.data(), m.size(), o) || o.dev != (deviceId & 0x1f) || o.cmd != DT1) continue;
        if (o.addr < addr || o.addr + o.size > addr + size || seen[o.addr]) continue;
        std::copy (o.data.begin(), o.data.end(), out.begin() + (o.addr - addr)); seen[o.addr] = true; got += o.size;
        if (progress) progress ((long) got, (long) size);
    }
    return true;
}

bool Session::readHandshake (uint32_t addr, uint32_t size, Bytes& out, std::string& err)
{
    abort_ = false; { std::lock_guard<std::mutex> l (m_); q_.clear(); }
    out.assign (size, 0); uint32_t got = 0;
    tx (buildRQD (deviceId, addr, size));
    Bytes m; Message o;
    while (true)
    {
        if (! next (m, timeoutMs)) { err = abort_ ? "cancelled" : "no answer"; return false; }
        if (! parse (m.data(), m.size(), o) || o.dev != (deviceId & 0x1f)) continue;
        if (o.cmd == ERR || o.cmd == RJC) { err = "rejected"; return false; }
        if (o.cmd == EOD) { tx (buildSimple (deviceId, ACK)); return got == size || (err = "short data", false); }
        if (o.cmd != DAT || o.addr < addr || o.addr + o.size > addr + size) continue;
        std::copy (o.data.begin(), o.data.end(), out.begin() + (o.addr - addr)); got += o.size;
        if (progress) progress ((long) got, (long) size);
        tx (buildSimple (deviceId, ACK));
    }
}

bool Session::write (uint32_t addr, const Bytes& data, std::string& err)
{
    abort_ = false; size_t pos = 0;
    while (pos < data.size())
    {
        if (abort_) { err = "cancelled"; return false; }
        const size_t n = std::min<size_t> (kMaxData, data.size() - pos);
        tx (buildDT1 (deviceId, addr + (uint32_t) pos, data.data() + pos, n)); pos += n;
        if (progress) progress ((long) pos, (long) data.size());
        if (pos < data.size()) sleep (gapMs);
    }
    return true;
}

bool Session::writeHandshake (uint32_t addr, const Bytes& data, std::string& err)
{
    abort_ = false; { std::lock_guard<std::mutex> l (m_); q_.clear(); }
    tx (buildWSD (deviceId, addr, (uint32_t) data.size()));
    if (! waitFlag (ACK, timeoutMs)) { err = abort_ ? "cancelled" : "no ACK for WSD"; return false; }
    size_t pos = 0;
    while (pos < data.size())
    {
        const size_t n = std::min<size_t> (kMaxData, data.size() - pos);
        tx (buildDAT (deviceId, addr + (uint32_t) pos, data.data() + pos, n)); pos += n;
        if (! waitFlag (ACK, timeoutMs)) { err = abort_ ? "cancelled" : "no ACK for DAT"; return false; }
        if (progress) progress ((long) pos, (long) data.size());
    }
    tx (buildSimple (deviceId, EOD));
    if (! waitFlag (ACK, timeoutMs)) { err = "no ACK for EOD"; return false; }
    return true;
}

void Session::pressKey (Key k) { tx (buildKey (deviceId, k)); }
void Session::sampleLoad() { tx (buildSampleLoad (deviceId)); }

bool Session::requestSample (int sample, sds::Header& h, std::vector<int16_t>& words, std::string& err)
{
    abort_ = false; { std::lock_guard<std::mutex> l (m_); q_.clear(); }
    const int ch = deviceId & 0x7f; tx (sds::buildRequest (ch, sample));
    Bytes m; bool have = false;
    while (! have) { if (! next (m, 4000)) { err = abort_ ? "cancelled" : "no dump header"; return false; } have = sds::parseHeader (m.data(), m.size(), h); }
    tx (sds::buildFlag (ch, sds::ACK, 0));
    words.clear(); int pk = 0;
    while (words.size() < h.length)
    {
        if (! next (m, timeoutMs)) { err = abort_ ? "cancelled" : "packet timeout"; tx (sds::buildFlag (ch, sds::Cancel, pk)); return false; }
        sds::Packet p; if (! sds::parsePacket (m.data(), m.size(), p)) continue;
        if (! p.ok) { tx (sds::buildFlag (ch, sds::NAK, p.number)); continue; }
        for (auto w : p.words) if (words.size() < h.length) words.push_back (w);
        tx (sds::buildFlag (ch, sds::ACK, p.number)); pk = p.number + 1;
        if (progress) progress ((long) words.size(), (long) h.length);
    }
    return true;
}

bool Session::sendSample (int sample, const sds::Header& hIn, const std::vector<int16_t>& words, std::string& err)
{
    abort_ = false; { std::lock_guard<std::mutex> l (m_); q_.clear(); }
    sds::Header h = hIn; h.ch = deviceId & 0x7f; h.sample = sample; h.length = (uint32_t) words.size(); tx (sds::buildHeader (h));
    Bytes m; int ch = 0, pkt = 0; sds::Id id = sds::ACK; bool go = false;
    for (int t = 0; t < 2000 && ! go; ++t)                                            // the S-760 answers ACK (or Cancel when memory is too small); without any answer after 2 s we continue (open loop)
    {
        if (! next (m, 2000)) { go = true; break; }
        if (sds::parseFlag (m.data(), m.size(), ch, id, pkt)) { if (id == sds::ACK) go = true; else if (id == sds::Cancel) { err = "cancelled by the S-760 (memory / loop points)"; return false; } }
    }
    size_t pos = 0; int number = 0;
    while (pos < words.size())
    {
        const size_t n = std::min<size_t> (40, words.size() - pos);
        for (int tries = 0; tries < 4; ++tries)
        {
            tx (sds::buildPacket (h.ch, number, words.data() + pos, n)); bool ok = false;
            if (next (m, 500) && sds::parseFlag (m.data(), m.size(), ch, id, pkt)) { if (id == sds::Cancel) { err = "cancelled by the S-760"; return false; } ok = id != sds::NAK; if (id == sds::Wait) { while (next (m, 5000) && ! (sds::parseFlag (m.data(), m.size(), ch, id, pkt) && id != sds::Wait)) {} ok = id == sds::ACK; } }
            else ok = true;                                                           // no answer: open loop
            if (ok) break;
            if (tries == 3) { err = "NAK"; return false; }
        }
        pos += n; number = (number + 1) & 0x7f;
        if (progress) progress ((long) pos, (long) words.size());
        if (abort_) { err = "cancelled"; return false; }
    }
    return true;
}
}
