#include "ScreenComponent.h"
#include "App.h"
#include <vector>

ScreenComponent::ScreenComponent()
{
    setOpaque (true);
    setWantsKeyboardFocus (true);
    updateSize();
}

void ScreenComponent::updateSize()
{
    setSize (s5::kW * scale + 2 * margin(), (mode760 ? 2 * s760::kH : s5::kH) * scale + 2 * margin());      // S-760: 640x400, every source row exactly 2 px (square pixels like the screenshots)
}

void ScreenComponent::setScale (int s)
{
    scale = juce::jmax (1, s);
    updateSize();
}

void ScreenComponent::setMode760 (bool on)
{
    if (mode760 == on) return;
    mode760 = on;
    setMouseCursor (on ? juce::MouseCursor::NoCursor : juce::MouseCursor::NormalCursor);     // the crosshair of the picture is the pointer
    updateSize();
    repaint();
}

void ScreenComponent::frameChanged()
{
    if (mode760)
    {
        std::vector<uint32_t> rgb ((size_t) s760::kW * s760::kH);
        scr760.toRgb (rgb.data());
        juce::Image::BitmapData bd (image760, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < s760::kH; ++y)
        {
            auto* line = reinterpret_cast<juce::PixelARGB*> (bd.getLinePointer (y));
            for (int x = 0; x < s760::kW; ++x)
            {
                const uint32_t c = rgb[(size_t) y * s760::kW + x];
                line[x].setARGB (255, (uint8_t) (c >> 16), (uint8_t) (c >> 8), (uint8_t) c);
            }
        }
        repaint();
        return;
    }
    std::vector<uint32_t> rgb ((size_t) s5::kW * s5::kH);
    scr.toRgb (rgb.data());
    juce::Image::BitmapData bd (image, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < s5::kH; ++y)
    {
        auto* line = reinterpret_cast<juce::PixelARGB*> (bd.getLinePointer (y));
        for (int x = 0; x < s5::kW; ++x)
        {
            const uint32_t c = rgb[(size_t) y * s5::kW + x];
            line[x].setARGB (255, (uint8_t) (c >> 16), (uint8_t) (c >> 8), (uint8_t) c);
        }
    }
    repaint();
}

juce::Point<int> ScreenComponent::toScreenPixel (juce::Point<int> p) const
{
    if (mode760)                                                     // 640x200 picture in a 640x400 window: every source row 2 px
    {
        p.x = juce::jlimit (0, s760::kW * scale - 1, p.x - margin()); p.y = juce::jlimit (0, 2 * s760::kH * scale - 1, p.y - margin());   // the pointer never leaves the picture, the black frame only shows the arms of the cross
        return { p.x / scale, p.y / (2 * scale) };
    }
    return { p.x / scale, p.y / scale };
}

int ScreenComponent::rowTop (int r) const
{
    return r * 2 * scale;                                                // all rows 2 px (also outside 0..199)
}

int ScreenComponent::rowHeight (int) const
{
    return 2 * scale;
}

// pointer cross, measured on the real unit: horizontal 18 px x 1 row, vertical 2 px x 9 rows, transparent square in the middle (2 px x 1 row)
void ScreenComponent::drawPointer (juce::Graphics& g) const
{
    if (! ptrIn || (hidePointer && hidePointer())) return;
    const auto q = toScreenPixel (ptr);
    const int m = margin(), mx = q.x, my = q.y;
    g.setColour (juce::Colours::white);
    const int rt = rowTop (my), rh = rowHeight (my);
    const int top = m + rt + ((rh - 2 * scale) / 2), bot = top + 2 * scale;        // horizontal arms exactly 2 px thick like the vertical ones
    g.fillRect (m + (mx - 8) * scale, top, 8 * scale, 2 * scale);
    g.fillRect (m + (mx + 2) * scale, top, 8 * scale, 2 * scale);
    g.fillRect (m + mx * scale, top - 8 * scale, 2 * scale, 8 * scale);              // vertical arms 8 px long like the horizontal ones
    g.fillRect (m + mx * scale, bot, 2 * scale, 8 * scale);
}

void ScreenComponent::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);   // nearest neighbour
    if (mode760)
    {
        g.saveState();
        g.setOrigin (margin(), margin());
        g.drawImage (image760, 0, 0, s760::kW * scale, 2 * s760::kH * scale, 0, 0, s760::kW, s760::kH);        // 640x200 -> 640x400: every row exactly 2 px, all pixels the same size
        g.restoreState();
        drawPointer (g);
        return;
    }
    g.drawImage (image, 0, 0, s5::kW * scale, s5::kH * scale, 0, 0, s5::kW, s5::kH);
}

void ScreenComponent::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    const auto p = toScreenPixel (e.getPosition());
    const int dir = e.mods.isRightButtonDown() ? +1 : -1;   // left lowers, right raises
    if (onShift) onShift (e.mods.isShiftDown());
    holdDir = onHold ? onHold (p.x, p.y, dir) : 0;      // decide before the click changes anything
    if (onMouseDown && onMouseDown (p.x, p.y, dir)) frameChanged();
    holdX = p.x; holdY = p.y; holdTicks = 0;
    if (holdDir != 0) startTimer (15);
}

void ScreenComponent::mouseMove (const juce::MouseEvent& e)
{
    const auto p = toScreenPixel (e.getPosition());
    ptr = e.getPosition(); ptrIn = true;
    if (onShift) onShift (e.mods.isShiftDown());
    const bool ch = onMouseMove && onMouseMove (p.x, p.y);
    updateOsCursor();
    if (ch) frameChanged(); else repaint();
}

void ScreenComponent::mouseDrag (const juce::MouseEvent& e)
{
    const auto p = toScreenPixel (e.getPosition());
    ptr = e.getPosition(); ptrIn = true;
    holdX = p.x; holdY = p.y;
    const bool ch = onMouseMove && onMouseMove (p.x, p.y);
    updateOsCursor();
    if (ch) frameChanged(); else repaint();
}

void ScreenComponent::mouseEnter (const juce::MouseEvent& e)
{
    ptr = e.getPosition(); ptrIn = true;
    repaint();
}

// S-550: the macOS arrow disappears inside a graph box (the ROM pointer is drawn instead); the S-760 always draws its own cross
void ScreenComponent::updateOsCursor()
{
    const bool hide = mode760 || (hidePointer && hidePointer());
    setMouseCursor (hide ? juce::MouseCursor::NoCursor : juce::MouseCursor::NormalCursor);
}

void ScreenComponent::mouseExit (const juce::MouseEvent&)
{
    ptrIn = false;
    setMouseCursor (mode760 ? juce::MouseCursor::NoCursor : juce::MouseCursor::NormalCursor);
    if (onMouseExit && onMouseExit()) frameChanged(); else repaint();
}

void ScreenComponent::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const auto p = toScreenPixel (e.getPosition());
    const int n = w.deltaY > 0 ? 1 : (w.deltaY < 0 ? -1 : 0);
    if (n == 0) return;
    if (onShift) onShift (e.mods.isShiftDown());
    if (onWheel && onWheel (p.x, p.y, n)) frameChanged();
}

void ScreenComponent::mouseUp (const juce::MouseEvent&)
{
    stopTimer(); holdDir = 0;
    if (onMouseUp && onMouseUp()) frameChanged();
}

// Holding the button repeats the change: quick start, then faster, then in bigger steps.
void ScreenComponent::timerCallback()
{
    ++holdTicks;                                       // 15 ms per tick
    const int ms = holdTicks * 15;
    if (ms < 300) return;                              // 0.3 s before it starts to run
    const int t = ms - 300;                            // time since the run started
    const int every = t < 300 ? 4 : (t < 700 ? 2 : 1); // every 60 ms, 30 ms, 15 ms
    if (holdTicks % every != 0) return;
    const int n = t < 300 ? 1 : (t < 700 ? 2 : (t < 1300 ? 4 : 8));
    if (onShift) onShift (juce::ModifierKeys::currentModifiers.isShiftDown());
    if (onWheel && onWheel (holdX, holdY, holdDir * n)) frameChanged();
}

bool ScreenComponent::keyPressed (const juce::KeyPress& k)
{
    if (! wantsKeys || ! wantsKeys() || ! onKey) return false;
    int code = 0; bool typed = false; lastKeySpecial = false;
    if (k.isKeyCode (juce::KeyPress::escapeKey)) code = 27;
    else if (k.isKeyCode (juce::KeyPress::returnKey)) code = 13;
    else if (k.isKeyCode (juce::KeyPress::leftKey)) code = 37;
    else if (k.isKeyCode (juce::KeyPress::rightKey)) code = 39;
    else if (k.isKeyCode (juce::KeyPress::backspaceKey)) code = 8;
    else if (k.isKeyCode (juce::KeyPress::deleteKey)) code = 46;
    else if (k.isKeyCode (juce::KeyPress::upKey)) code = 38;
    else if (k.isKeyCode (juce::KeyPress::downKey)) code = 40;
    else if (k.isKeyCode (juce::KeyPress::homeKey)) code = 36;
    else if (k.isKeyCode (juce::KeyPress::endKey)) code = 35;
    else if (k.getModifiers().isCommandDown() || k.getModifiers().isCtrlDown())         // Ctrl / Cmd + A C X V (label block)
    {
        const int c = (int) k.getKeyCode();
        if (c == 'A' || c == 'C' || c == 'X' || c == 'V' || c == 'a' || c == 'c' || c == 'x' || c == 'v')
        {
            code = (c & ~32) | 0x20000;
            if ((code & 0xffff) == 'V') s5::App::get().clip = juce::SystemClipboard::getTextFromClipboard().toStdString();
        }
    }
    else { const int c = (int) k.getTextCharacter(); if (c >= 32 && c < 127) { code = c; typed = true; } }
    lastKeySpecial = code != 0 && ! typed && (code == 37 || code == 39 || code == 46 || code == 36 || code == 35 || code == 38 || code == 40);
    if (code == 0) return true;                      // swallow other keys while typing
    if (k.getModifiers().isShiftDown() && (code & 0xffff) != 0 && ! (code >= 32 && code < 127)) code |= 0x10000;
    if (onKey (code)) frameChanged();
    if ((code & 0xffff) == 'C' || (code & 0xffff) == 'X') juce::SystemClipboard::copyTextToClipboard (s5::App::get().clip);
    return true;
}
