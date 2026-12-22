#pragma once
// Roland S-760 System Exclusive (MIDI Implementation v1.00, 18 Nov 1993; Docs/S760_MIDI_Implementation.pdf, OCR: Docs/Handbuch_OCR/S760_MIDI_Implementation.txt)
//  - Roland exclusive:  F0 41 dev 34 cmd [addr(4) size(4) | addr(4) data..] sum F7   (cmd RQ1 11, DT1 12, WSD 40, RQD 41, DAT 42, ACK 43, EOD 45, ERR 4E, RJC 4F)
//  - front panel keys of the RC-100 type remote (DT1 to 01 00 00 10, from the RC-760 readme; NOT in the Roland document, not checked on a real unit)
//  - MIDI Sample Dump Standard (universal, F0 7E ch 01/02/03/7C..7F), device id = channel
// No JUCE dependency: the MIDI ports are plugged in as std::function (see Platform/MidiLink760).
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace s760::sx
{
using Bytes = std::vector<uint8_t>;

constexpr uint8_t kRoland = 0x41, kModel = 0x34;
enum Cmd : uint8_t { RQ1 = 0x11, DT1 = 0x12, WSD = 0x40, RQD = 0x41, DAT = 0x42, ACK = 0x43, EOD = 0x45, ERR = 0x4e, RJC = 0x4f };
constexpr uint32_t kMaxData = 256;                        // data bytes per DT1 / DAT (Roland limit)

// ---- addresses: 4 x 7 bit, linear = a*2^21 + b*2^14 + c*2^7 + d ----
constexpr uint32_t A (uint32_t a, uint32_t b, uint32_t c, uint32_t d) { return (a << 21) | (b << 14) | (c << 7) | d; }
Bytes    encodeAddr (uint32_t linear);
uint32_t decodeAddr (const uint8_t* p);
uint8_t  checksum (const uint8_t* p, size_t n);            // (128 - sum % 128) % 128 over address + data (or size)

// address map (document p.4, checked against the scan): every record is a series of nibble pairs "0000aaaa 0000bbbb" (value = aaaabbbb)
struct Area { const char* name; uint32_t base, recSize, count; };
constexpr Area kVolume      { "Volume",        A (0, 0, 0, 0),   32,  1 };
constexpr Area kPerformance { "Performance",   A (0, 1, 0, 0),   512, 64 };
constexpr Area kExtPerf     { "ExtPerformance",A (0, 3, 0, 0),   256, 64 };      // EQ
constexpr Area kPatch       { "Patch",         A (0, 4, 0, 0),   512, 128 };
constexpr Area kPartial     { "Partial",       A (0, 8, 0, 0),   256, 256 };     // do not DT1-write the 256th partial (document *3-2)
constexpr Area kSample      { "Sample",        A (0, 0x0c, 0, 0), 96, 512 };
constexpr Area kExtPartial  { "ExtPartial",    A (1, 0, 0, 0) + A (0, 2, 0, 0), 256, 256 };   // 01 02 00 00
constexpr uint32_t kSampleLoadReq = A (1, 0, 0, 0);                              // 01 00 00 00, size 4, data 02 00 00 00 (document table 6, DT1 one way only)
constexpr uint32_t kTempArea      = A (1, 0, 0, 0) + A (0, 6, 0, 0);             // 01 06 00 00 (not described)
constexpr uint32_t kPanelKey      = A (1, 0, 0, 0x10);                           // 01 00 00 10 (RC-760)
inline uint32_t recAddr (const Area& a, int n) { return a.base + (uint32_t) n * a.recSize; }

// ---- messages ----
struct Message
{
    uint8_t cmd = 0, dev = 0;
    uint32_t addr = 0, size = 0;       // RQ1 / RQD / WSD: size;  DT1 / DAT: size = data.size()
    Bytes data;
};
Bytes buildRQ1 (int dev, uint32_t addr, uint32_t size);
Bytes buildRQD (int dev, uint32_t addr, uint32_t size);
Bytes buildWSD (int dev, uint32_t addr, uint32_t size);
Bytes buildDT1 (int dev, uint32_t addr, const uint8_t* d, size_t n);               // n <= 256
Bytes buildDAT (int dev, uint32_t addr, const uint8_t* d, size_t n);
Bytes buildSimple (int dev, uint8_t cmd);                                           // ACK, EOD, ERR, RJC
bool  parse (const uint8_t* p, size_t n, Message& out);                             // false: not S-760 / bad checksum / malformed

// ---- parameter values (nibble pairs) ----
Bytes   packBytes (const uint8_t* v, size_t n);        // 8 bit values -> 2 bytes each
Bytes   unpackBytes (const uint8_t* p, size_t n);      // n even
Bytes   packName (const std::string& s, int len = 16); // ASCII 32..127, space padded
std::string unpackName (const uint8_t* p, int len = 16);
void    put8 (Bytes& rec, size_t off, int v);          // one value (two bytes) at record offset
int     get8 (const Bytes& rec, size_t off, bool sign = false);
void    put16 (Bytes& rec, size_t off, int v);         // 4 nibbles aaaa bbbb cccc dddd
int     get16 (const Bytes& rec, size_t off);
void    put32 (Bytes& rec, size_t off, uint32_t v);    // 8 nibbles (sample addresses: 24 bit word + 8 bit fraction)
uint32_t get32 (const Bytes& rec, size_t off);

// ---- record layouts (offsets in the 7 bit address space of a record; OCR of the tables, not checked on a real unit) ----
namespace off
{
// Table 5, Sample (96 bytes)
namespace Smp { enum { Name = 0x00, Start = 0x20, SusStart = 0x28, SusEnd = 0x30, RelStart = 0x38, RelEnd = 0x40, LoopMode = 0x48, SusTune = 0x4c, RelTune = 0x4e,
                       SegTop = 0x50, SegLen = 0x54, Freq = 0x58, OrigKey = 0x5a, Size = 0x60 }; }
// Table 2, Performance (512 bytes): 32 parts
namespace Perf { enum { Name = 0x00, PatchSel = 0x20 /*2 B x 32*/, MidiCh = 0x60 /*1 B x 32*/, Level = 0x80 /*2 B x 32, bit 7 = MIDI ch on*/, ZoneLo = 0xc0, ZoneHi = 0x100, FadeLo = 0x140, FadeHi = 0x180,
                        ProgChgSw = 0x1c0, BendSw = 0x1c4, ModSw = 0x1c8, HoldSw = 0x1cc, PhaseLock = 0x1d0, VolSw = 0x1d4, AftSw = 0x1d8, AftMode = 0x1dc /*4 B each: 16 channel bits*/, VelCurve = 0x1e0 /*2 B x 16*/, Size = 0x200 }; }
// Table 2-1, Extended Performance (256 bytes): 8 EQ
namespace Eq { enum { HiGain = 0x00, HiFreq = 0x10, LoGain = 0x20, LoFreq = 0x30, OutAssign = 0x40, Pan = 0x80, PanSw = 0xc0, PartMode = 0xc4, Solo1 = 0xc8, Solo2 = 0xcc, Mute1 = 0xd0, Mute2 = 0xd4, Size = 0x100 }; }   // 2 B x 8 (EQ) / x 32 (parts); switches: 4 B = 16 channel bits
// Table 3, Patch (512 bytes)
namespace Pat { enum { Name = 0x00, ProgChg = 0x20, TotalPan = 0x24, Level = 0x26, OutAssign = 0x28, Priority = 0x2a, CutoffOffs = 0x2c, VelSensOffs = 0x2e, Octave = 0x30, Coarse = 0x32, Fine = 0x34,
                       SmtCtrlSel = 0x36, SmtCtrlSens = 0x38, OutAssign8 = 0x3a, AnalogFeel = 0x3c, OutAssign4 = 0x3e, PartialSel = 0x40 /*2 B x 88 keys 21..108, -1 off*/, AssignType = 0x100 /*2 B x 88: 0 poly 1 mono 2..17 Ext*/,
                       BendPitchUp = 0x140, BendPitchDown = 0x142, BendTva = 0x144, BendTvf = 0x146, AtPitch = 0x148, AtTva = 0x14a, AtTvf = 0x14c, AtLfoRate = 0x14e, AtLfoPitch = 0x150, AtLfoTva = 0x152, AtLfoTvf = 0x154,
                       ModLfoRate = 0x156, ModLfoPitch = 0x158, ModLfoTva = 0x15a, ModLfoTvf = 0x15c, TvfResoOffs = 0x15e, CtrlSelect = 0x160, CtrlPitch = 0x162, CtrlTva = 0x164, CtrlTvf = 0x166, CtrlLfoRate = 0x168,
                       CtrlLfoPitch = 0x16a, CtrlLfoTva = 0x16c, CtrlLfoTvf = 0x16e, TvaAttackOffs = 0x170, TvaReleaseOffs = 0x172, AtLfoPan = 0x174, ModLfoPan = 0x176, CtrlLfoPan = 0x178, Size = 0x200 }; }
// Table 4 / 4-1, Partial (256 bytes): 4 SMT slots of 0x20 bytes at 0x20, 0x40, 0x60, 0x80
namespace Par { enum { Name = 0x00, Slot1 = 0x20, SlotStep = 0x20, Level = 0x3c, TvfMode = 0x96, TvfCutoff = 0x98, TvfReso = 0x9a, TvfVelCurve = 0x9c, TvfCurveRatio = 0x9e, TvfTimeVel = 0xa0, TvfCutVel = 0xa2,
                       TvfLevel = 0xa4 /*L0,1,2,3 (2 B each)*/, TvfTime = 0xac /*T1..T4*/, EnvTvfDepth = 0xb4, EnvPitchDepth = 0xb6, TvfKfPoint = 0xb8, EnvTimeKf = 0xba, EnvDepthKf = 0xbc, TvfCutoffKf = 0xbe,
                       TvaVelCurve = 0xc0, TvaCurveRatio = 0xc2, TvaTimeVel = 0xc4, TvaLevel = 0xc6 /*L0,1,2,3*/, TvaTime = 0xce /*T1..T4*/, TvaKfPoint = 0xd8, TvaEnvTimeKf = 0xda, TvaLevelKf = 0xde,
                       LfoWave = 0xe0, LfoRate = 0xe2, LfoKeySync = 0xe4, LfoDelay = 0xe6, LfoDelayKf = 0xe8, LfoDetune = 0xea, LfoPitch = 0xec, LfoTvf = 0xee, LfoTva = 0xf0, TvfRelVel = 0xf4, TvaRelVel = 0xf6,
                       SubEnable = 0xf8 /*4 x 2 B*/, Size = 0x100 };
             // inside a slot (Table 4-1, 22 bytes): Sample select 0x00 (16 bit, -1 off), PitchKF 0x04, Level 0x06, Pan 0x08 (-32..32, 33 random .. 38 alternate), Coarse 0x0a, Fine 0x0c, VelLo 0x0e, FadeLo 0x10, VelHi 0x12, FadeHi 0x14
             // per slot also: out assign (8 outs) 0x38, level 0x3c, out assign 0x3e (slot 1; slots 2-4 have panning / coarse / fine / SMT vel ctrl at +0x18..+0x1e, out assign (4 stereo) at +0x58 in the OCR)
             namespace Slot { enum { Sample = 0x00, PitchKf = 0x04, Level = 0x06, Pan = 0x08, Coarse = 0x0a, Fine = 0x0c, VelLo = 0x0e, FadeLo = 0x10, VelHi = 0x12, FadeHi = 0x14, Size = 0x16 }; } }
}

// ---- front panel keys (RC-100 / RC-760 remote): DT1 to 01 00 00 10, 2 data bytes ----
enum class Key : uint16_t
{
    Mode = 0x0001, Performance = 0x0002, System = 0x0004, Patch = 0x0005, Partial = 0x0006, Sample = 0x0007, Disk = 0x0008,
    Mark = 0x0100, Command = 0x0102, Jump = 0x0105, Exit = 0x0106, F1 = 0x0107, F2 = 0x0108, F3 = 0x0109, F4 = 0x010a, F5 = 0x010b, F6 = 0x010c,
    Home = 0x0203, Menu = 0x0204, LcdDown = 0x0206, LcdLeft = 0x0207, LcdRight = 0x0208, LcdUp = 0x0209, Down = 0x020a, Left = 0x020b, Right = 0x020c, Up = 0x020d, S1 = 0x020e, S2 = 0x020f,
    Dec = 0x0300, Inc = 0x0301, N0 = 0x0302, N1 = 0x0303, N2 = 0x0304, N3 = 0x0305, N4 = 0x0306, N5 = 0x0307, N6 = 0x0308, N7 = 0x0309, N8 = 0x030a, N9 = 0x030b, Enter = 0x030c
};
const std::vector<Key>& allKeys();
const char* keyName (Key k);                              // "MODE", "F1", "INC" ...
bool keyFromName (const std::string& n, Key& k);
Bytes buildKey (int dev, Key k);                          // F0 41 dev 34 12 01 00 00 10 hi lo sum F7
Bytes buildSampleLoad (int dev);                          // DT1 01 00 00 00: loads from the current drive the sample named in the volume memory (one way only)

// ---- other (non exclusive) messages the S-760 understands, for the remote / panic function ----
Bytes rpnPitchBendRange (int ch, int semitones);          // B0 64 00 / 65 00 / 06 mm / 26 00 (document p.1)
Bytes rpnMasterFineTune (int ch, int msb, int lsb);       // RPN 1
Bytes allNotesOff (int ch);                               // B0 7B 00
Bytes panic();                                            // all notes off + all sound off style reset on 16 channels (B0 7B 00, B0 40 00, B0 79 00)

// ---- MIDI Sample Dump Standard (document p.8-9): the S-760 uses the device id as channel ----
namespace sds
{
enum Id : uint8_t { IdHeader = 0x01, IdPacket = 0x02, IdRequest = 0x03, Wait = 0x7c, Cancel = 0x7d, NAK = 0x7e, ACK = 0x7f };
struct Header { int ch = 0, sample = 0, bits = 16; uint32_t periodNs = 0, length = 0, susStart = 0, susEnd = 0; int loopType = 0x7f; };   // 0 forward, 1 back/forth, 7F off
struct Packet { int ch = 0, number = 0; std::vector<int16_t> words; bool ok = true; };                                                  // 40 words per packet
Bytes buildRequest (int ch, int sample);
Bytes buildHeader (const Header& h);
Bytes buildPacket (int ch, int number, const int16_t* w, size_t n);       // n <= 40, rest padded with 0
Bytes buildFlag (int ch, Id id, int packet);                               // ACK / NAK / Cancel / Wait
bool  parseHeader (const uint8_t* p, size_t n, Header& h);
bool  parsePacket (const uint8_t* p, size_t n, Packet& pk);
bool  parseFlag (const uint8_t* p, size_t n, int& ch, Id& id, int& packet);
inline uint32_t periodFromRate (double hz) { return (uint32_t) (1e9 / hz + 0.5); }
}

// ---- session: sending, handshake, requests, panel, sample dump ----
class Session
{
public:
    std::function<void (const uint8_t*, size_t)> send;                 // MIDI out (one complete message)
    std::function<void (const Message&)> onMessage;                    // Roland messages that nobody is waiting for (panel edits, bulk from the unit)
    int  deviceId = 0;                                                 // 0-31: must match System > MIDI > Device ID of the S-760
    int  gapMs = 25;                                                   // >= 20 ms between DT1 (one way)
    int  timeoutMs = 1500;
    std::function<void (int ms)> sleepFn;                              // test hook
    std::function<void (long done, long total)> progress;

    void receive (const uint8_t* p, size_t n);                         // feed every incoming message here (MIDI-in thread)
    void cancel() { abort_ = true; }
    std::string logText();

    // blocking (worker thread)
    bool read (uint32_t addr, uint32_t size, Bytes& out, std::string& err);            // RQ1 -> DT1 ... (one way)
    bool readHandshake (uint32_t addr, uint32_t size, Bytes& out, std::string& err);   // RQD -> DAT, ACK, ... EOD
    bool write (uint32_t addr, const Bytes& data, std::string& err);                   // DT1 in chunks (one way)
    bool writeHandshake (uint32_t addr, const Bytes& data, std::string& err);          // WSD / ACK / DAT / ACK ... EOD / ACK
    bool readRecord (const Area& a, int n, Bytes& out, std::string& err) { return read (recAddr (a, n), a.recSize, out, err); }
    bool writeRecord (const Area& a, int n, const Bytes& d, std::string& err) { return write (recAddr (a, n), d, err); }
    bool setValue (uint32_t addr, int v, std::string& err) { const uint8_t b[2] = { (uint8_t) ((v >> 4) & 15), (uint8_t) (v & 15) }; return write (addr, Bytes (b, b + 2), err); }   // one 8 bit parameter, live

    void sleepMs (int ms) { sleep (ms); }
    void sendMessage (const Bytes& m) { tx (m); }                      // any complete MIDI message (logged)
    void pressKey (Key k);                                             // front panel key (no answer)
    void sampleLoad();                                                 // Table 6

    bool requestSample (int sample, sds::Header& h, std::vector<int16_t>& words, std::string& err);   // SDS: dump request, header, packets
    bool sendSample (int sample, const sds::Header& h, const std::vector<int16_t>& words, std::string& err);

private:
    void sleep (int ms);
    void tx (const Bytes& m);
    void note (const char* dir, const uint8_t* p, size_t n);
    bool next (Bytes& m, int ms);                                      // next received message (false on timeout / cancel)
    bool waitFlag (uint8_t cmd, int ms);
    std::mutex m_, lg_;
    std::condition_variable cv_;
    std::vector<Bytes> q_;
    std::vector<std::string> log_;
    std::atomic<bool> abort_ { false };
};
}
