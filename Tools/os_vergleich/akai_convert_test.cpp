#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <fstream>
#include <iterator>
#include <cstdio>
#include <cstring>
#include <cmath>
#define private public
#include "Source/Screen760/S760Ui.h"
#undef private
using namespace s760;
int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %s line %d\n", #c, __LINE__); ++fails; } } while (0)
static void enc (uint8_t* p, const char* s) { for (int i = 0; i < 12; ++i) { char c = *s ? *s++ : ' '; p[i] = c >= '0' && c <= '9' ? c - '0' : c == ' ' ? 10 : c >= 'A' && c <= 'Z' ? 11 + c - 'A' : c == '#' ? 37 : 10; } }
static void w16 (uint8_t* p, int v) { p[0] = v & 255; p[1] = (v >> 8) & 255; }
static void w32 (uint8_t* p, long v) { for (int i = 0; i < 4; ++i) p[i] = (v >> (8 * i)) & 255; }
void shot (Ui& u, const std::string& n) { Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data());
  std::ofstream o ("/tmp/ak_" + n + ".ppm", std::ios::binary); o << "P6\n640 200\n255\n"; for (uint32_t c : rgb) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); } }
int main()
{
    // synthetic S1000 CD image, built after the public description (not a real disc)
    const int B = 8192, parts = 2, psz = 40;
    std::vector<uint8_t> img ((size_t) B * psz * parts + B, 0);
    for (int p = 0; p < parts; ++p)
    {
        uint8_t* P = img.data() + (size_t) p * psz * B;
        w16 (P, psz);
        uint8_t* fat = P + 0x70a; for (int b = 0; b < 3; ++b) w16 (fat + 2 * b, 0x4000);
        for (int v = 0; v < 2; ++v)
        {
            uint8_t* ve = P + 0xca + 16 * v; char nm[16]; std::snprintf (nm, sizeof nm, "VOL %c%d", 'A' + p, v + 1); enc (ve, nm); w16 (ve + 12, 1); w16 (ve + 14, 3 + v * 15);
            const int vb = 3 + v * 15; uint8_t* dir = P + (size_t) vb * B; w16 (fat + 2 * vb, 0x8000);
            // sample: 20000 words, loop until release 13000..18000, 44.1 kHz, root C3 (60)
            const long words = 20000; const int sb = vb + 1; const long ssz = 150 + words * 2;
            uint8_t* fe = dir; enc (fe, "PIANO C3"); fe[16] = 's'; fe[17] = ssz & 255; fe[18] = (ssz >> 8) & 255; fe[19] = ssz >> 16; w16 (fe + 20, sb);
            std::vector<uint8_t> sf ((size_t) ssz, 0); sf[0] = 3; sf[1] = 1; sf[2] = 60; enc (sf.data() + 3, "PIANO C3"); sf[16] = 1; sf[19] = 1; w32 (sf.data() + 26, words); w32 (sf.data() + 34, words - 1);
            w32 (sf.data() + 38, 18000); w32 (sf.data() + 44, 5000); w16 (sf.data() + 138, 44100);
            for (long i = 0; i < words; ++i) { const int16_t x = (int16_t) (12000 * std::sin (i * 0.05)); sf[150 + 2 * i] = x & 255; sf[151 + 2 * i] = (x >> 8) & 255; }
            const int nb = (int) ((ssz + B - 1) / B);
            for (int k = 0; k < nb; ++k) { std::memcpy (P + (size_t) (sb + k) * B, sf.data() + (size_t) k * B, (size_t) std::min<long> (B, ssz - (long) k * B)); w16 (fat + 2 * (sb + k), k + 1 < nb ? sb + k + 1 : 0x8000); }
            // program: 2 keygroups
            const int pb = sb + nb; uint8_t* pe = dir + 24; char pn[16]; std::snprintf (pn, sizeof pn, "PIANO %d", v + 1); enc (pe, pn); pe[16] = 'p'; pe[17] = 450 & 255; pe[18] = 450 >> 8; w16 (pe + 20, pb); w16 (fat + 2 * pb, 0x8000);
            uint8_t* pr = P + (size_t) pb * B; pr[0] = 1; enc (pr + 3, pn); pr[42] = 2;
            for (int g = 0; g < 2; ++g) { uint8_t* kg = pr + 150 * (g + 1); kg[0] = 2; kg[3] = g ? 61 : 36; kg[4] = g ? 96 : 60; kg[12] = 5; kg[13] = 50; kg[14] = 80; kg[15] = 30; enc (kg + 34, "PIANO C3"); kg[34 + 12] = 0; kg[34 + 13] = 127; }
        }
    }
    w16 (img.data() + (size_t) psz * parts * B, 0x8000);
    auto rd = [&] (uint64_t off, size_t n, uint8_t* dst) { if (off + n > img.size()) return false; std::memcpy (dst, img.data() + off, n); return true; };
    AkaiDisk d; CHECK (d.open (rd, img.size())); CHECK (d.parts.size() == 2); CHECK (d.parts[0].vols.size() == 2); CHECK (d.parts[1].vols[1].name == "VOL B2");
    CHECK (d.listFiles (0, 1)); CHECK (d.parts[0].vols[1].files.size() == 2);
    DiskVolume out; std::string err; CHECK (d.convertPrograms (0, 1, { 1 }, out, err) == 1);
    CHECK (out.samples.size() == 1 && out.partials.size() == 2 && out.patchKey.size() == 1);
    if (! out.samples.empty()) { const auto& sm = out.samples[0]; std::printf ("sample %s words %ld fc %d key %d loop %ld..%ld mode %d first %d\n", sm.name.c_str(), sm.words, sm.fcode, sm.key, sm.susS, sm.susE, sm.loopMode, sm.pcm[20]);
        CHECK (sm.words == 20000 && sm.fcode == 1 && sm.key == 60 && sm.susS == 13000 && sm.susE == 18000 && sm.pcm[20] == (int16_t) (12000 * std::sin (20 * 0.05))); }
    if (! out.patchKey.empty()) { CHECK (out.patchKey[0][36 - 21] == 0 && out.patchKey[0][61 - 21] == 1 && out.patchKey[0][100 - 21] == -1); std::printf ("patch '%s' partial '%s'\n", out.patchNames[0].c_str(), out.partials[0].name.c_str()); }
    // Ui: CD on ID 4, Convert Load
    std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary); std::vector<uint8_t> Bf ((std::istreambuf_iterator<char> (f)), {});
    Ui u; u.setFloppy ("L701_1.OUT", Bf); u.memVol = u.floppy.volumes[0]; u.memLoaded = true;
    u.onCd = [&] { Ui::CdDev c; c.id = 4; c.name = "AKAI DEMO CD"; c.size = img.size(); c.read = rd; return c; };
    u.go ("DiskConvert"); u.diskCd = 4;
    CHECK (u.akaiOn()); 
    u.mouseMove (100, 8 * 8 + 4); shot (u, "liste");
    const size_t np0 = u.mem().patchKey.size(), ns0 = u.mem().samples.size();
    u.mouseDown (100, 8 * 8 + 4, -1); u.mouseUp(); CHECK (u.akMarks.count (0));
    u.mouseMove (12 * 16, 6 * 8 + 4); std::printf ("field %d\n", u.akaiFieldAt (12 * 16, 6 * 8 + 4)); { bool rr = u.mouseDown (12 * 16, 6 * 8 + 4, 1); std::printf ("ret %d vol %d ov %d\n", rr, u.akVol, (int) u.overlay); } u.mouseUp(); CHECK (u.akVol == 1 && u.akMarks.empty());
    u.mouseMove (100, 8 * 8 + 4); u.mouseDown (100, 8 * 8 + 4, -1); u.mouseUp(); shot (u, "markiert");
    u.mouseMove (300, 195); u.mouseDown (300, 195, -1); u.mouseUp();
    CHECK (u.akSt == 1); u.mouseMove (300, 122); shot (u, "dialog");
    u.mouseDown (300, 122, -1); u.mouseUp(); CHECK (u.akSt == 2);                     // No = add to the memory
    shot (u, "scan"); for (int i = 0; i < 70; ++i) u.tick (20); shot (u, "working");
    for (int i = 0; i < 2000 && u.akSt != 0; ++i) u.tick (20);
    CHECK (u.akSt == 0);
    CHECK (u.mem().patchKey.size() == np0 + 1 && u.mem().samples.size() == ns0 + 1);
    // Yes = clear the memory first
    u.mouseDown (100, 8 * 8 + 4, -1); u.mouseUp(); u.mouseDown (300, 195, -1); u.mouseUp(); CHECK (u.akSt == 1);
    u.mouseDown (200, 122, -1); u.mouseUp(); for (int i = 0; i < 3000 && u.akSt != 0; ++i) u.tick (20);
    CHECK (u.mem().patchKey.size() == 1 && u.mem().samples.size() == 1 && u.mem().partials.size() == 2);
    shot (u, "fertig");
    u.mouseMove (4 * 16, 6 * 8 + 4); u.mouseDown (4 * 16, 6 * 8 + 4, 1); u.mouseUp(); CHECK (u.akPart == 1); u.mouseMove (4 * 16, 6 * 8 + 4); shot (u, "partB");
    std::printf ("status part: %s\n", u.statusButtons().c_str());
    std::printf (fails ? "akai: %d failures\n" : "akai: ok\n", fails);
}
