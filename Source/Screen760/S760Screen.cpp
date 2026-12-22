#include "S760Screen.h"
#include <algorithm>

#include "../Screen/FontData.inc"

namespace s760
{
static int hexv (char c) { return c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10; }

// 8x8 glyph: the 16 row font of the S-550 screen has every row twice, so each second row is taken
// own symbols (codes 1-31: check box, bullet, document, digits ...) are drawn with a 2 px margin on the left (bit 0 = pixels 2-3)
static void glyphCustom (int code, uint8_t out[8])
{
    if (code == 1)                                    // check box (empty square) in front of function keys
    {
        static const uint8_t b[8] = { 0x00, 0x7E, 0x42, 0x42, 0x42, 0x42, 0x7E, 0x00 };
        std::copy (b, b + 8, out); return;
    }
    if (code == 2)                                    // bullet in front of the current menu item
    {
        static const uint8_t b[8] = { 0x00, 0x00, 0x18, 0x3C, 0x3C, 0x18, 0x00, 0x00 };
        std::copy (b, b + 8, out); return;
    }
    if (code == 3)                                    // check mark of a marked file
    {
        static const uint8_t b[8] = { 0x00, 0x02, 0x04, 0x08, 0x90, 0x60, 0x40, 0x00 };
        std::copy (b, b + 8, out); return;
    }
    if (code == 5)                                    // vertical separator line (tabs, fields): the font bar glyph looks like a colon
    {
        static const uint8_t b[8] = { 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08 };
        std::copy (b, b + 8, out); return;
    }
    if (code >= 16 && code <= 25)                     // small digit (4 x 6 pixels) of the program number column: codes 16 + digit
    {
        static const char* sd[10][6] = {
            { ".XX.", "X..X", "X..X", "X..X", "X..X", ".XX." }, { "..X.", ".XX.", "..X.", "..X.", "..X.", ".XXX" },
            { ".XX.", "X..X", "...X", ".XX.", "X...", "XXXX" }, { "XXXX", "...X", ".XX.", "...X", "X..X", ".XX." },
            { "X...", "X.X.", "X.X.", "XXXX", "..X.", "..X." }, { "XXXX", "X...", "XXX.", "...X", "...X", "XXX." },
            { ".XX.", "X...", "XXX.", "X..X", "X..X", ".XX." }, { "XXXX", "...X", "..X.", ".X..", ".X..", ".X.." },
            { ".XX.", "X..X", ".XX.", "X..X", "X..X", ".XX." }, { ".XX.", "X..X", "X..X", ".XXX", "...X", ".XX." } };
        std::fill (out, out + 8, 0);
        for (int r = 0; r < 6; ++r)
            for (int k = 0; k < 4; ++k)
                if (sd[code - 16][r][k] == 'X') out[r + 1] = (uint8_t) (out[r + 1] | (0x40 >> k));     // pixels 1-4 of the cell (+2 px margin)
        return;
    }
    if (code >= 6 && code <= 15)                     // bold narrow digit (5 x 6 pixels) of the part number "01" - "16": codes 6 + digit
    {
        static const char* bd[10][6] = {
            { ".XXX.", "XX.XX", "XX.XX", "XX.XX", "XX.XX", ".XXX." }, { ".XX..", "XXX..", ".XX..", ".XX..", ".XX..", "XXXX." },
            { ".XXX.", "XX.XX", "...XX", "..XX.", ".XX..", "XXXXX" }, { "XXXX.", "...XX", ".XXX.", "...XX", "XX.XX", ".XXX." },
            { "..XXX", ".XXXX", "XX.XX", "XXXXX", "...XX", "...XX" }, { "XXXXX", "XX...", "XXXX.", "...XX", "XX.XX", ".XXX." },
            { ".XXX.", "XX...", "XXXX.", "XX.XX", "XX.XX", ".XXX." }, { "XXXXX", "...XX", "..XX.", ".XX..", ".XX..", ".XX.." },
            { ".XXX.", "XX.XX", ".XXX.", "XX.XX", "XX.XX", ".XXX." }, { ".XXX.", "XX.XX", "XX.XX", ".XXXX", "...XX", ".XXX." } };
        std::fill (out, out + 8, 0);
        for (int r = 0; r < 6; ++r)
            for (int k = 0; k < 5; ++k)
                if (bd[code - 6][r][k] == 'X') out[r + 1] = (uint8_t) (out[r + 1] | (0x80 >> k));
        return;
    }
    if (code == 26) { static const uint8_t b[8] = { 0x00, 0x7C, 0xC6, 0xC6, 0xC6, 0xC6, 0x7C, 0x00 }; std::copy (b, b + 8, out); return; }   // ring (MIDI filter: through)
    if (code == 27) { static const uint8_t b[8] = { 0x10, 0x54, 0x7C, 0xFE, 0x7C, 0x54, 0x10, 0x00 }; std::copy (b, b + 8, out); return; }   // sun (all channels)
    if (code < 32 || code > 126) { std::fill (out, out + 8, 0); return; }
    std::fill (out, out + 8, 0);
}

void Screen::glyphRows (char ch, uint8_t out[8])
{
    const int code = (unsigned char) ch;
    if (code == 0x7f) { static const uint8_t k7f[8] = { 0x00, 0x00, 0x00, 0x3f, 0x3f, 0x00, 0x00, 0x00 }; std::copy (k7f, k7f + 8, out); return; }       // ROM glyph 0x7f = thick dash in names of stereo samples (OS table 0x89400; photo 03799cfe)
    if (code == 4 || code == 3)                       // the document symbol and its mouse-over form (FontS760Sym.inc; the form uses code 3: 28 is the narrow "13", 0x7f belongs to the ROM)
    {
        static const uint8_t kSym[2][8] = {
#include "FontS760Sym.inc"
        };
        std::copy (kSym[code == 4 ? 0 : 1], kSym[code == 4 ? 0 : 1] + 8, out);
        return;
    }
    if (code >= 0x80)                                 // arrows, bars, hex digits ... of the real display font
    {
        static const uint8_t kHi[128][8] = {
#include "FontS760Hi.inc"
        };
        std::copy (kHi[code - 0x80], kHi[code - 0x80] + 8, out);
        return;
    }
    if (code >= 32 && code <= 126)                    // printable: bold plane of the real font (8 columns of 2 px, bit 7 = leftmost, rows 0-7)
    {
        static const uint8_t kRom[95][8] = {
#include "FontS760.inc"
        };
        std::copy (kRom[code - 32], kRom[code - 32] + 8, out);
        return;
    }
    if (code < 32 && code != 4 && code != 5 && (code < 6 || code > 15))   // real OS glyphs (narrow digits 0x10-0x1f, boxes, ...)
    {
        static const uint8_t kLo[32][8] = {
#include "FontS760Lo.inc"
        };
        std::copy (kLo[code == 1 ? 12 : code], kLo[code == 1 ? 12 : code] + 8, out);   // code 1 = check box = OS glyph 0x0c
        return;
    }
    glyphCustom (code, out);
    for (int r = 0; r < 8; ++r) out[r] = (uint8_t) (out[r] >> 1);
}

void Screen::pixel (int x, int y, Col c)
{
    if (x >= 0 && x < kW && y >= 0 && y < kH) fb[(size_t) y * kW + x] = (uint8_t) c;
}

// One screen pixel of the real unit is 2 logical pixels wide (320x200): every shape starts and ends on an even column, no half pixels.
// Odd edges round up to the next even column; a shape is never narrower than one screen pixel.
void Screen::fill (int x, int y, int w, int h, Col c)
{
    if (w <= 0) return;
    const int l = (x + 1) & ~1;
    int r = (x + w + 1) & ~1;
    if (r <= l) r = l + 2;
    for (int yy = std::max (0, y); yy < std::min (kH, y + h); ++yy)
        for (int xx = std::max (0, l); xx < std::min (kW, r); ++xx)
            fb[(size_t) yy * kW + xx] = (uint8_t) c;
}

void Screen::frame (int x, int y, int w, int h, Col c)
{
    fill (x, y, w, 1, c); fill (x, y + h - 1, w, 1, c);
    fill (x, y, 2, h, c); fill (x + w - 2, y, 2, h, c);                  // vertical lines 2 px: as thick as the 1-row horizontal ones on the stretched screen
}

void Screen::dither (int x, int y, int w, int h, Col a, Col b)
{
    for (int yy = y; yy < y + h; ++yy)
        for (int xx = x; xx < x + w; ++xx)
            pixel (xx, yy, (((xx >> 1) + yy) & 1) ? b : a);                       // checker on the native pixels (2 logical px wide): S-750 / S-760 screenshots, period 2 native px
}

int Screen::cells (const std::string& s)
{
    int n = 0;
    for (char ch : s) if (ch != ',') ++n;
    return n;
}

void Screen::textOs (int row, int col, const std::string& codes, Col fg)
{
    static const uint8_t kLo2[32][8] = {
#include "FontS760Lo.inc"
    };
    for (size_t i = 0; i < codes.size(); ++i)
    {
        const int c = codes[i] & 31, cc = col + (int) i;
        if (cc < 0 || cc >= kCols) continue;
        for (int r = 0; r < 8; ++r)
            for (int k = 0; k < 8; ++k)
                if ((kLo2[c][r] >> (7 - k)) & 1) fill (cc * kCellW + 2 * k, row * kCellH + r, 2, 1, fg);
    }
}

void Screen::text (int row, int col, const std::string& s, Col fg, int bg)
{
    int c = col;
    int xoff = 0;   // +2 px for every comma before (comma gets its own 2 px gap)
    for (size_t i = 0; i < s.size(); ++i)
    {
        const bool comma = s[i] == ',' && i > 0;
        const int cc = comma ? c - 1 : c;
        if (cc >= 0 && cc < kCols && row >= 0 && row < kRows)
        {
            if (bg >= 0 && ! comma) cellFill (row, cc, 1, 1, (Col) bg);
            uint8_t g[8];
            glyphRows (s[i], g);
            if (comma) { fill (cc * kCellW + 17 + xoff, row * kCellH + 6, 2, 2, fg); xoff += 4; continue; }   // comma: 2x2 px dot in the gap after the previous cell
            const int shift = xoff;
            for (int r = 0; r < 8; ++r)
                for (int k = 0; k < 8; ++k)
                    if ((g[r] >> (7 - k)) & 1) fill (cc * kCellW + 2 * k + shift, row * kCellH + r, 2, 1, fg);
        }
        if (! comma) ++c;
    }
}

void Screen::textPx (int x, int y, const std::string& s, Col fg, int pitch)
{
    for (size_t i = 0; i < s.size(); ++i)
    {
        uint8_t g[8];
        glyphRows (s[i], g);
        for (int r = 0; r < 8; ++r)
            for (int k = 0; k < 8; ++k)
                if ((g[r] >> (7 - k)) & 1) fill (x + (int) i * pitch + 2 * k, y + r, 2, 1, fg);
    }
}

void Screen::hexPx (int x, int y, const std::string& hex, Col fg)
{
    static const char* const bd[16][6] = {
        { ".XXX.", "XX.XX", "XX.XX", "XX.XX", "XX.XX", ".XXX." }, { ".XX..", "XXX..", ".XX..", ".XX..", ".XX..", "XXXX." },
        { ".XXX.", "XX.XX", "...XX", "..XX.", ".XX..", "XXXXX" }, { "XXXX.", "...XX", ".XXX.", "...XX", "XX.XX", ".XXX." },
        { "..XXX", ".XXXX", "XX.XX", "XXXXX", "...XX", "...XX" }, { "XXXXX", "XX...", "XXXX.", "...XX", "XX.XX", ".XXX." },
        { ".XXX.", "XX...", "XXXX.", "XX.XX", "XX.XX", ".XXX." }, { "XXXXX", "...XX", "..XX.", ".XX..", ".XX..", ".XX.." },
        { ".XXX.", "XX.XX", ".XXX.", "XX.XX", "XX.XX", ".XXX." }, { ".XXX.", "XX.XX", "XX.XX", ".XXXX", "...XX", ".XXX." },
        { ".XXX.", "XX.XX", "XX.XX", "XXXXX", "XX.XX", "XX.XX" }, { "XXXX.", "XX.XX", "XXXX.", "XX.XX", "XX.XX", "XXXX." },
        { ".XXXX", "XX...", "XX...", "XX...", "XX...", ".XXXX" }, { "XXXX.", "XX.XX", "XX.XX", "XX.XX", "XX.XX", "XXXX." },
        { "XXXXX", "XX...", "XXXX.", "XX...", "XX...", "XXXXX" }, { "XXXXX", "XX...", "XXXX.", "XX...", "XX...", "XX..." } };
    for (size_t i = 0; i < hex.size(); ++i)
    {
        const char ch = hex[i];
        const int v = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10 : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : -1;
        if (v < 0) continue;
        for (int r = 0; r < 6; ++r)
            for (int k = 0; k < 5; ++k)
                if (bd[v][r][k] == 'X') fill (x + (int) i * 14 + 2 * k, y + 1 + r, 2, 1, fg);
    }
}

void Screen::field (int row, int col, int w, const std::string& s0, Col fg, int bg, Align a)
{
    std::string s = s0;
    while (cells (s) > w) s.pop_back();
    if (bg >= 0) cellFill (row, col, w, 1, (Col) bg);
    int off = 0;
    if (a == Align::Right) off = w - cells (s);
    else if (a == Align::Center) off = (w - cells (s)) / 2;
    text (row, col + off, s, fg, -1);
}

void Screen::toRgb (uint32_t* dst) const
{
    for (size_t i = 0; i < fb.size(); ++i) dst[i] = kRgb[fb[i] & 7];
}
}

