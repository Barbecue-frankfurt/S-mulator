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
int main(){ int bad = 0; Ui u; u.go ("DiskLoad"); u.diskCd = 1;
 for (int y = 60; y < 180; ++y) for (int x = 220; x < 600; x += 2) {
   u.overlay = Ui::Overlay::SelectDrive; u.mouseMove (x, y); Screen s; u.render (s); std::vector<uint32_t> rgb ((size_t) kW * kH); s.toRgb (rgb.data());
   const uint32_t c = rgb[(size_t) y * kW + x] & 0xffffff; const int h = u.hoverIdx;
   const bool barHere = h >= 0 && h < 10 && y / 8 == 9 + h && x >= 16 * 16 && x < 32 * 16;
   const bool onBar = (c == (rgb[(size_t) (9 + (h < 0 ? 0 : h)) * 8 * kW + 300] & 0xffffff)) && h >= 0;
   if (h >= 0 && h < 10 && y / 8 != 9 + h) { ++bad; if (bad < 5) std::printf ("row mismatch x %d y %d hover %d\n", x, y, h); }
   const int before = u.diskCd; u.mouseDown (x, y, -1); u.mouseUp();
   if (h >= 0 && h < 9 && u.diskCd != h) { ++bad; if (bad < 10) std::printf ("click mismatch x %d y %d hover %d -> %d\n", x, y, h, u.diskCd); }
   if (h < 0 && u.diskCd != before && u.overlay == Ui::Overlay::None) { ++bad; if (bad < 10) std::printf ("changed without hover x %d y %d\n", x, y); }
   u.diskCd = 1; u.overlay = Ui::Overlay::None; u.go ("DiskLoad"); (void) barHere; (void) onBar; }
 std::printf ("selectdrive: %d mismatches\n", bad); }
