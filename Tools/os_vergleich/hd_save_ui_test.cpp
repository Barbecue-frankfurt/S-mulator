// Disk Save onto a hard disk image through the UI (18.12.)
#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <fstream>
#include <iterator>
#include <cstdio>
#define private public
#include "Source/Screen760/S760Ui.h"
#undef private
using namespace s760;
int bad = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL %d: %s\n", __LINE__, #c); ++bad; } } while (0)
std::vector<std::vector<uint32_t>> shots;
void shot (Ui& u) { Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data()); shots.push_back (rgb); }
std::vector<uint8_t> rd (const char* p) { std::ifstream f (p, std::ios::binary); return std::vector<uint8_t> ((std::istreambuf_iterator<char> (f)), {}); }
int main (int, char** argv)
{
    FILE* f = std::fopen (argv[3], "r+b"); if (! f) return 1;
    std::fseek (f, 0, SEEK_END); const uint64_t size = (uint64_t) std::ftell (f);
    Ui u; u.setFloppy ("L701_1.OUT", rd (argv[1])); u.setFloppy ("L701_2.OUT", rd (argv[2]));
    u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.selectPerf (0);
    u.onHd = [&] (int id) { Ui::CdDev d; if (id == 1) { d.id = 1; d.name = "HD10"; d.size = size; d.read = [f] (uint64_t o, size_t n, uint8_t* p) { std::fseek (f, (long) o, SEEK_SET); return std::fread (p, 1, n, f) == n; }; } return d; };
    int writes = 0;
    u.onHdWrite = [&] (int id, uint64_t o, const uint8_t* p, size_t n) { ++writes; std::fseek (f, (long) o, SEEK_SET); return id == 1 && std::fwrite (p, 1, n, f) == n; };
    u.go ("DiskSave"); u.mouseMove (5, 5); shot (u);                                   // floppy mode (FDD)
    u.diskCd = 1; CHECK (u.hdSaveMode()); u.mouseMove (5, 5); shot (u);
    CHECK (u.svHdList().size() == 1 && u.svHdList()[0].first == "MLT:Rock MLT Set");
    u.mouseDown (10 * 16, 8 * 8 + 4, -1); CHECK (u.svHdMark.size() == 1 && u.svHdMark[0]);
    u.mouseMove (5, 5); shot (u);
    u.mouseDown (2 * 128 + 40, 195, -1);                                               // Save
    CHECK (u.svSt == Ui::SvSt::Working && u.svHd); CHECK (writes > 0);
    std::fflush (f);
    for (int i = 0; i < 6; ++i) u.tick (300); shot (u);
    for (int i = 0; i < 400 && u.svSt != Ui::SvSt::Idle; ++i) u.tick (300);
    CHECK (u.svSt == Ui::SvSt::Idle);
    u.mouseMove (5, 5); shot (u);
    const RolandHd* h = u.rolandAt (1); CHECK (h && h->nVol == 1 && h->nSample == 34);
    // the same once more: Same Name Found (Overwrite Switch Off)
    u.sys.overwrite = 0; u.mouseDown (10 * 16, 8 * 8 + 4, -1); u.mouseDown (2 * 128 + 40, 195, -1);
    std::printf ("st %d mark %zu %d same %d %d ow %d busy %d\n", (int) u.svSt, u.svHdMark.size(), u.svHdMark.empty() ? -1 : u.svHdMark[0], u.svHdCnt.same[0], u.svHdCnt.same[4], u.sys.overwrite, (int) u.svBusy());
    CHECK (u.svSt == Ui::SvSt::SameName); CHECK (u.svHdCnt.same[0] == 1 && u.svHdCnt.same[4] == 34);
    u.mouseMove (300, 141); shot (u);
    u.mouseDown (400, 140, -1); CHECK (u.svSt == Ui::SvSt::Idle);                        // Cancel
    // Target Patch with ID BTS, one patch
    u.svTg = 2; u.svId = "BTS"; u.svHdMark.clear(); u.mouseDown (10 * 16, 8 * 8 + 4, -1); u.mouseMove (5, 5); shot (u);
    u.mouseDown (2 * 128 + 40, 195, -1); for (int i = 0; i < 400 && u.svSt != Ui::SvSt::Idle; ++i) u.tick (300);
    h = u.rolandAt (1); CHECK (h && h->nPatch == 8);
    // CD-ROM / ME7: Can't Execute
    u.svSt = Ui::SvSt::Idle; u.diskCd = 7; u.mouseDown (2 * 128 + 40, 195, -1); CHECK (u.svSt == Ui::SvSt::CantExec);
    std::fclose (f);
    std::ofstream o ("/tmp/hdsaveui.ppm", std::ios::binary); o << "P6\n640 " << 200 * shots.size() << "\n255\n";
    for (auto& r : shots) for (uint32_t c : r) { char q[3] = { (char) (c >> 16), (char) (c >> 8), (char) c }; o.write (q, 3); }
    std::printf ("hdsaveui: %d wrong\n", bad); return bad != 0;
}
