#pragma once
// S-760 "CRT" screen (OP-760-1 digital RGB output): 640x200 pixels, 8 colours (1 bit per channel),
// 40 columns x 25 rows of 16x8 pixel cells (8x8 font, every pixel column doubled).
// Pure C++ (no JUCE), so it can be tested.  The host shows it stretched to 640x450 (the pixels are not square: about 4:3 on a real monitor).
// Source: photos of a real S-760 (video grabber, 16:9 stretched; the picture here is rebuilt to 640x200).
#include <cstdint>
#include <string>
#include <vector>

namespace s760
{
constexpr int kW = 640, kH = 200, kCols = 40, kRows = 25, kCellW = 16, kCellH = 8;

// the 8 colours of the digital RGB output
enum Col : uint8_t { Black = 0, Blue, Green, Cyan, Red, Magenta, Yellow, White, NumCols };

// RGB of each colour.  Same project palette as the S-550 screen (PixelScreen.h): Blue, White, Yellow, Cyan, Red, Black, Violet (= magenta).
// Only the green is new (status line, menu titles); it is kept calm, not the glaring green of the monitor.
constexpr uint32_t kRgb[NumCols] = {
    0x000000,   // Black
    0x3000fc,   // Blue     (S-760 only: measured on the S-750 screenshot, flat blue = 48/0/252; the S-550 keeps its own panel blue)
    0x78ff49,   // Green    (set by the user 09.12.: 78ff49)
    0x4efffe,   // Cyan     (S-760 only: measured on the S-750 screenshot, flat core 78/255/254)
    0xe2262a,   // Red      (active tab, current item)
    0xe64be6,   // Magenta  (the S-550 violet)
    0xfff82c,   // Yellow   (11.12.: from the comparison screenshot 13.55: device shows 254/242/67, the emulator palette e6f343 appeared as 230/238/88 on the user screen; corrected through the display transform fitted from 7 palette colours (error up to ~9 per channel) -> fff82c; was e6f343)
    0xffffff    // White    (bars, buttons, text)
};

enum class Align { Left, Right, Center };

class Screen
{
public:
    Screen() { clear(); }
    void clear (Col c = Blue) { fb.assign ((size_t) kW * kH, (uint8_t) c); thin.assign ((size_t) kH, 0); hair.assign ((size_t) kH, 0); }
    const uint8_t* pixels() const { return fb.data(); }
    uint8_t at (int x, int y) const { return fb[(size_t) y * kW + x]; }
    // a first / last row of a character cell is shown 3 px high in the window; a row marked thin is shown 2 px (full-height symbols: the frame lines are as thick as the others)
    void setThin (int y) { if (y >= 0 && y < kH) thin[(size_t) y] = 1; }
    bool isThin (int y) const { return y >= 0 && y < kH && thin[(size_t) y] != 0; }
    // hair line: a (non edge) row is shown as a half row (1 px of the unit = 2 px in the window): side 1 = line in the upper half, the lower half shows the next row; side 2 = line in the lower half, the upper half shows the previous row
    void setHair (int y, int side) { if (y > 0 && y < kH - 1) hair[(size_t) y] = (uint8_t) side; }
    int hairSide (int y) const { return y >= 0 && y < kH ? hair[(size_t) y] : 0; }

    void fill (int x, int y, int w, int h, Col c);                        // pixel rectangle
    void frame (int x, int y, int w, int h, Col c);                        // 1 pixel outline
    void dither (int x, int y, int w, int h, Col a, Col b);                // checkerboard
    void pixel (int x, int y, Col c);
    // text in cells: row 0-24, col 0-39; bg < 0: transparent
    // A comma takes no cell of its own: it sits in the right half of the previous cell ("0,4sec" is 5 cells wide), as on the real screen.
    void text (int row, int col, const std::string& s, Col fg, int bg = -1);
    void textOs (int row, int col, const std::string& codes, Col fg);   // raw OS glyphs 0x00-0x1f (header words like Part/Ch)
    // text at a pixel position with an own character pitch (labels of the function keys are 14 px per character)
    void textPx (int x, int y, const std::string& s, Col fg, int pitch = kCellW);
    void hexPx (int x, int y, const std::string& hex, Col fg);    // MIDI Monitor: bold narrow hex digits 5x6 native px, pitch 14 logical px (letters A-F are drawn after the digits' style: guess)
    static int cells (const std::string& s);
    // text inside a field of w cells starting at col (padded with the background colour)
    void field (int row, int col, int w, const std::string& s, Col fg, int bg, Align a = Align::Left);
    void lit (int row, int col, int w) { for (int y = row * kCellH; y < (row + 1) * kCellH; ++y) for (int x = col * kCellW; x < (col + w) * kCellW && x < kW; ++x) { uint8_t& p = fb[(size_t) (y * kW + x)]; p = p == (uint8_t) Blue ? (uint8_t) White : (uint8_t) Blue; } }   // lit bar: background white, every drawn pixel blue (label of a Dec/Inc bar)
    void cellFill (int row, int col, int w, int h, Col c) { fill (col * kCellW, row * kCellH, w * kCellW, h * kCellH, c); }

    void toRgb (uint32_t* dst) const;                                      // 640x200 RGB

    static void glyphRows (char ch, uint8_t out[8]);                       // 8 rows of 8 columns (bit 7 = left) of one ROM glyph
private:
    std::vector<uint8_t> fb;
    std::vector<uint8_t> thin;
    std::vector<uint8_t> hair;
};
}
