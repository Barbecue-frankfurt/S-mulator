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
static std::vector<uint8_t> rd (const std::string& p) { std::ifstream f (p, std::ios::binary); return std::vector<uint8_t> ((std::istreambuf_iterator<char> (f)), std::istreambuf_iterator<char>()); }
int main (int, char** argv) {
  Ui u; u.setFloppy ("L706_3.OUT", rd (std::string (argv[1]) + "/L706_3.OUT")); u.setPage ("DiskLoad"); u.diskCd = 9;
  for (int tg : { 0, 2 }) { u.tgSel = tg; for (int y : { 8, 9, 12 }) { u.mouseMove (100, y * 8 + 4); std::printf ("tg %d row %d hides %d status [%s]\n", tg, y, (int) u.hidesPointer(), u.statusButtons().c_str()); } }
  u.tgSel = 0; u.mouseDown (3 * 16, 5 * 8 + 4, -1); u.mouseUp(); std::printf ("overlay %d\n", (int) u.overlay);
  for (int y = 40; y < 140; y += 8) { u.mouseMove (60, y); std::printf (" y %d hov %d hides %d\n", y, u.hoverIdx, (int) u.hidesPointer()); }
}
