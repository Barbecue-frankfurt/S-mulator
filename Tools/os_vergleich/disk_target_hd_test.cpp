#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <cstdio>
#define private public
#include "Source/Screen760/S760Ui.h"
#undef private
using namespace s760;
int main (int, char** argv) {
 FILE* f = std::fopen (argv[1], "rb"); std::fseek (f, 0, SEEK_END); const uint64_t size = (uint64_t) std::ftell (f);
 Ui u;
 u.onHd = [&] (int id) { Ui::CdDev d; if (id == 1) { d.id = 1; d.name = "HD10"; d.size = size; d.read = [f] (uint64_t o, size_t n, uint8_t* p) { std::fseek (f, (long) o, SEEK_SET); return std::fread (p, 1, n, f) == n; }; } return d; };
 u.setPage ("DiskLoad"); u.diskCd = 1;
 const RolandHd* h = u.rolandAt (1);
 for (int tg = 0; tg <= 7; ++tg) { u.tgSel = tg; u.markAll (true); std::printf ("tg %d files %zu  first [%s]\n", tg, u.markedSrc().size(), tg ? (h->items (tg).empty() ? "" : h->items (tg)[0].first.c_str()) : ""); u.markAll (false); }
 u.tgSel = 2; u.diskMarks = 0; u.diskMarks.flip (2);
 u.mouseDown (2 * 8 * 16 + 20, 24 * 8 + 2, -1); u.mouseUp(); if (u.ldSt == Ui::LdSt::Confirm) { u.mouseDown (200, 122, -1); u.mouseUp(); }
 int g = 0; while (u.ldSt != Ui::LdSt::Idle && g++ < 20000) u.tick (30);
 int cmp = 0; for (auto& s : u.memVol.samples) cmp += s.complete;
 std::printf ("HD Pach 3: patches %zu [%s] partials %zu samples %zu complete %d ticks %d\n", u.memVol.patchKey.size(), u.memVol.patchNames.empty() ? "" : u.memVol.patchNames[0].c_str(), u.memVol.partials.size(), u.memVol.samples.size(), cmp, g);
 return 0; }
