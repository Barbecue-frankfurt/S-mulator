#include "Pages.h"
#include <algorithm>
#include <cmath>

namespace s5::pages
{
int panelH = 385;

void tabText (Screen& s, int faceX, const std::string& t, const CellOpts& o, int faceW)
{
    if (t.size() == 3)                                   // photos: S U B / C O M: glyph cells at x+8, x+28, x+48 of a 76 px face
    {
        CellOpts c = o; c.align = Align::Left;
        for (int i = 0; i < 3; ++i) s.cell (1, (faceX + 8 + 20 * i) / 16.0 + 1, 1, std::string (1, t[(size_t) i]), c);
        return;
    }
    s.cell (1, faceX / 16.0 + 1, faceW / 16.0, t, o);
}

void frame (Screen& s, const std::string& title, bool popupButtons, bool subRed, const std::vector<std::string>* names, bool comRed)
{
    s.clear();
    s.raw (0, 0, kW, kH, Black);
    s.raw (8, 3 * kRowH + 1, 624, panelH, Panel);                // photos: panel 624 px = 39 character cells (scale re-derived from the 8 px key pitch); canvas offset 8

    // Buttons (photos, panel coordinates): light ones 80 px wide at a 96 px pitch from x 16, Dec / Inc 96 px wide; y 19..34
    struct B { const char* t; int x, w; bool light; };
    const B btn[] = { { "MODE", 8 + 16, 80, true }, { "MENU", 8 + 112, 80, true }, { "SUB", 8 + 208, 80, true }, { "COM", 8 + 304, 80, true },
                      { popupButtons ? "Sel" : "Dec", 8 + 400, 96, false }, { popupButtons ? "exit" : "Inc", 8 + 512, 96, false } };
    int bi = 0;
    for (const auto& b : btn)
    {
        CellOpts o;
        o.bg = -1;
        o.fg = b.light ? ((subRed && std::string (b.t) == "SUB") || (comRed && std::string (b.t) == "COM") ? Red : Ink) : Black;
        o.align = Align::Center;
        std::string t = b.t;
        if (names && bi >= 2 && bi - 2 < (int) names->size() && ! (*names)[(size_t) bi - 2].empty()) t = (*names)[(size_t) bi - 2];
        if (t == " ") t.clear();
        const bool shadow = b.light && ! t.empty();           // photos: a labelled light button has a panel-blue shadow, 4 px right, 2 px below (the face is 4 px narrower)
        if (shadow)                                           // ROM tiles 0..19 (0x1A00 table, pixel exact): face 18 px (y 17..34), text 2 px higher, shadow bar y 17..36, line from the left face edge
        {
            s.raw (b.x, 17, b.w - 4, 18, White); const Col sh = o.fg == Red ? Red : Panel;          // red label: red shadow
            s.raw (b.x + b.w - 4, 17, 4, 20, sh); s.raw (b.x, 35, b.w, 2, sh); o.dy = 0;
        }
        else if (b.light) s.raw (b.x, 17, b.w, 18, White);                // blank light button: same height as the labelled ones (y 17..34)
        else { s.raw (b.x, 17, b.w, 18, Cyan); o.dy = 0; }                  // Dec / Inc / Sel / exit: same height and text line as the light buttons
        if (b.light) tabText (s, b.x, t, o, b.w);
        else if (t.size() == 3) { o.align = Align::Left; s.cell (1, (b.x + 16) / 16.0 + 1, 3, t, o); }   // photos: Dec / Inc / Sel start one cell inside the box
        else s.cell (1, b.x / 16.0 + 1, b.w / 16.0, t, o);
        ++bi;
    }
    CellOpts t; t.fg = Red; t.align = Align::Left; t.dy = 1;
    s.cell (2, (8 + 384) / 16.0 + 1, 15, title, t);           // photos: the title starts at panel x 384 (cell 24) on every page
}

void keyboard (Screen& s, bool, int oct) { keyboardPlay (s, oct); }     // every keyboard of the S-550 uses the geometry measured on the PLAY-Split photos

int pianoKey (int x, int y)
{
    if (y < 341 || y >= 379 || x < 26 || x >= 600) return -1;
    static const int semi[7] = { 0, 2, 4, 5, 7, 9, 11 }, bx[5] = { 8, 28, 56, 74, 92 }, bn[5] = { 1, 3, 6, 8, 10 };
    const int w = std::min (35, (x - 26) / 16);
    int n = w / 7 * 12 + semi[w % 7];
    if (y < 361)                                                    // black keys: 12 px wide at +8 / +28 / +56 / +74 / +92 of each octave, 20 px high
        for (int o = 0; o < 5; ++o)
            for (int i = 0; i < 5; ++i)
                if (x >= 24 + 112 * o + bx[i] && x < 24 + 112 * o + bx[i] + 12) n = o * 12 + bn[i];
    return n;
}

// PLAY-Split Disp keyboard (S-550 photo, canvas coordinates): pale area y 307..396 over the full panel width; range line y 324..325 from x 24 to 601 with an end tick at each end
// (red above, blue below); 36 white keys with a 16 px pitch (2 px line + 14 px key) in a box x 24..601 / y 341..378; black keys 12 x 20 px at +8 / +28 / +56 / +74 / +92 of each octave;
// labels C2..C7 (A4 red) under the box and "2nd" / "1st" at the right edge, all ROM cells (codes 0xE2.. / 0xDC.. / 0xFC..)
void keyboardPlay (Screen& s, int oct)
{
    s.setShift (0);
    s.raw (8, 307, 624, 89, White);
    s.raw (24, 324, 578, 2, Ink);
    for (int x : { 24, 600 }) { s.raw (x, 317, 2, 8, Red); s.raw (x, 326, 2, 8, Ink); }
    s.raw (24, 341, 578, 2, Ink); s.raw (24, 377, 578, 2, Ink);
    for (int k = 0; k <= 36; ++k) s.raw (24 + 16 * k, 341, 2, 38, Ink);
    static const int blackAt[5] = { 8, 28, 56, 74, 92 };
    for (int o = 0; o < 5; ++o)
        for (int b : blackAt) s.raw (24 + 112 * o + b, 341, 12, 20, Blue);
    // the labels are single ROM cells (two small characters each): rows 1..8 of the 8x10 cell, every pixel 2 x 2
    static const uint8_t kLab[15][10] = {
#include "FontRomLabels.inc"
    };
    auto rom = [&] (int x, int y, int idx, Col c)
    {
        for (int r = 1; r <= 8; ++r)
            for (int k = 0; k < 8; ++k)
                if ((kLab[idx][r] >> (7 - k)) & 1) s.raw (x + 2 * k, y + 2 * (r - 1), 2, 2, c);
    };
    for (int i = 0; i < 6; ++i)
    {
        const int n = 2 + oct + i;
        if (n >= 0 && n <= 9) rom (24 + 16 * 7 * i, 380, n, Ink);                 // C0..C9
    }
    { const int wA = 19 - 7 * oct; if (wA >= 0 && wA < 36) rom (24 + 16 * wA, 380, 10, Red); }      // A4 follows the shifted keyboard (guess: the photos only show the unshifted one)
    rom (600, 308, 11, Red); rom (616, 308, 12, Red);                                // 2nd
    rom (600, 326, 13, Ink); rom (616, 326, 14, Ink);                                // 1st
}

PatchPrm defaultPatchPrm()
{
    PatchPrm d;
    d.rows = { { "Key Mode", "Normal" }, { "Key Assign", "Rotary" }, { "Unison Detune", "4" },
               { "V-Sw Thresh.", "64" }, { "V-Mix Ratio", "0" }, { "P.Bend Range", "12" },
               { "A.T Assign", "Bend +" }, { "A.T Sense", "127" }, { "Oct.Shift", "0" },
               { "Output Assign", "Out1" }, { "Level", "127" } };
    return d;
}

const char* nameChars() { return " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-+.,&#/'()!?:;*_=<>@"; }

int textBoxWidth (int len)
{
    const auto sp = Screen::charSpans (std::string ((size_t) len, 'W'));
    return sp.empty() ? 4 : Screen::mono ? sp.back().x1 : sp.back().x1 + 4;      // photos: the box is exactly len cells wide
}

void textBox (Screen& s, int row, double col, int len, const std::string& text, int cursor)
{
    const int bx = (int) std::lround ((col - 1) * 16);
    s.raw (bx, row * kRowH - 1, textBoxWidth (len), kRowH + 1, Black);
    CellOpts f; f.fg = White; f.dy = 0;
    s.cell (row, col, 40, text, f);
    if (cursor < 0) return;
    std::string t = text;
    if ((int) t.size() <= cursor) t.resize ((size_t) cursor + 1, ' ');
    const auto sp = Screen::charSpans (t);
    const int i = std::min (cursor, (int) sp.size() - 1);
    const int sx = (int) ((col - 1) * 16) + 2;
    s.raw (sx + sp[(size_t) i].x0, row * kRowH - 1, sp[(size_t) i].x1 - sp[(size_t) i].x0, kRowH + 1, Cyan);
    if (t[(size_t) i] != ' ') s.glyph (sx + sp[(size_t) i].gx, row * kRowH + 1, t[(size_t) i], Ink, true);
}

int tableDx = 0;                                                    // columns the character table is moved (Disk Label: one column further left)
static constexpr int kTabX0 = 440, kTabY = 5 * kRowH;                // top left of the table (photos: x 440, rows 5..14)

int nameTableHit (int x, int y)
{
    const int kTabX = kTabX0 + tableDx * 16;
    if (x < kTabX || x >= kTabX + 160 || y < kTabY || y >= kTabY + 10 * kRowH) return -1;
    return ((y - kTabY) / kRowH) * 10 + (x - kTabX) / 16;
}

void nameTable (Screen& s, int hoverCell)
{
    const int save = 4;
    (void) save;
    s.setShift (0);
    for (int c = 0; c < 100; ++c)
    {
        const int row = 5 + c / 10; const double col = 28.5 + tableDx + c % 10;      // photos: x 440, 10 x 10 cells
        const bool hov = c == hoverCell;
        CellOpts o; o.bg = hov ? Red : White; o.fg = hov ? White : Blue; o.align = Align::Center; o.dy = 0;
        if (c < 95)
            s.cell (row, col, 1, std::string (1, (char) (32 + c)), o);
        else
        {
            s.cell (row, col, 1, "", o);
            const int x = (col - 1) * 16, y = row * kRowH - 1;
            const Col fg = hov ? White : Red;
            if (c == 95) s.glyph (x + 1, y + 2, (char) 7, hov ? White : Blue, true);                  // ROM checkerboard 0x7F
            if (c == 96 || c == 97) s.glyph (x + 1, y + 2, c == 96 ? 'I' : 'D', fg, true);
            if (c == 98 || c == 99) s.glyph (x + 1, y + 2, (char) (c == 98 ? 10 : 9), fg, true);      // ROM arrows 0xB6 / 0xB7
        }
    }
    s.raw (kTabX0 + tableDx * 16, 5 * kRowH - 1, 160, 2, Panel);                 // photos: the table starts at y row * 18 + 1
    s.setShift (0);
}

bool nameTableAction (int cell, std::string& text, int& cur, int len)
{
    text.resize ((size_t) len, ' ');
    if (cell < 0 || cell >= 100) return false;
    if (cell < 95)
    {
        text[(size_t) cur] = (char) (32 + cell);
        cur = std::min (len - 1, cur + 1);
        return true;
    }
    if (cell == 96) { text.insert ((size_t) cur, " "); text.resize ((size_t) len, ' '); return true; }
    if (cell == 97) { text.erase ((size_t) cur, 1); text.resize ((size_t) len, ' '); return true; }
    if (cell == 98) { if (cur == 0) return false; --cur; return true; }
    if (cell == 99)
    {
        int n = len;
        while (n > 0 && text[(size_t) n - 1] == ' ') --n;
        const int lim = std::min (len - 1, n);
        if (cur >= lim) return false;
        ++cur; return true;
    }
    return false;                                              // shaded block: no function known
}

void patchPrm (Screen& s, const PatchPrm& d)
{
    panelH = 341;                                                    // photo: the pale keyboard area ends the panel at y 396
    {
        std::vector<std::string> nm { "", "", d.menu == 2 ? "EXE" : "", "" };
        frame (s, "EDIT-Patch PRM", d.menu != 0, d.menu == 1, &nm, d.menu == 2);
    }
    if (d.src >= 0)                      // header while the SUB / COM menus are in use: which patch is edited (E.) or taken as source (C.)
    {
        CellOpts h; h.fg = Yellow; h.dy = 1;
        s.cell (2, 2.5, 9, d.src == 0 ? "E.Source" : "C.Source", h);
        CellOpts hi; hi.fg = Yellow; hi.dy = 1;
        if (d.srcSelected) { hi.bg = Cyan; hi.fg = Ink; }
        s.cell (2, 13.5, 3, d.srcId, hi);
    }
    s.setShift (0);
    if (d.idSelected) s.cell (3, 2.5, 3, d.id, { Cyan, Ink, Align::Left, 0 });
    else s.cell (3, 2.5, 3, d.id, { -1, White, Align::Left, 1 });
    CellOpts nm; nm.fg = Cyan; nm.dy = 1;
    s.cell (3, 6.5, 12, d.name, nm);

    for (size_t i = 0; i < d.rows.size(); ++i)
    {
        const int r = 4 + (int) i;
        CellOpts lab; lab.fg = Yellow;
        s.cell (r, 6.5, 15, d.rows[i].first, lab);
        CellOpts v; v.align = Align::Right;
        if ((int) i == d.selected) { v.bg = Cyan; v.fg = Ink; }
        else if ((int) i == d.hoverRow) { v.bg = Cyan; v.fg = Ink; }
        s.cell (r, 20.5, 7, d.rows[i].second, v);
    }
    CellOpts lab; lab.fg = Yellow;
    s.cell (16, 6.5, 5, "Name", lab);
    textBox (s, 16, 15.5, 12, d.nameField, d.nameCursor);
    s.setShift (0);
    keyboard (s, false, d.oct);
    if (d.showTable) nameTable (s, d.tableHover);
    if (d.menu) s.popup (d.menuX, 4, d.menuItems, d.menuSel);       // the pull-down hides everything beneath it
}
}
