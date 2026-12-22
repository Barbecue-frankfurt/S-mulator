#include "MidiLink760Ui.h"
#include <algorithm>
#include "MidiLink760.h"
#include "../Midi760/VolumeSysex.h"

namespace s760
{
MidiLink760& link760() { static MidiLink760 l; return l; }

namespace
{
juce::PropertiesFile* settings()
{
    static juce::ApplicationProperties props;
    static bool ready = false;
    if (! ready)
    {
        ready = true;
        juce::PropertiesFile::Options o;
        o.applicationName = "S-mulator"; o.filenameSuffix = ".midi760.settings"; o.osxLibrarySubFolder = "Application Support";
       #if JUCE_LINUX || JUCE_BSD
        o.folderName = "~/.config";
       #else
        o.folderName = "";
       #endif
        props.setStorageParameters (o);
    }
    return props.getUserSettings();
}

int navShown[6] = { 0, 0, 0, 0, 0, 0 };                          // entry of each page menu that the unit shows (last page we took it to / resync)
void navResync760 (s760::Ui& ui);
struct Cfg { juce::String out, in; int dev = 0; bool remote = true, wasOpen = false, followPage = true, directMenu = true; int menuStart = 0; };
Cfg& cfg()
{
    static Cfg c; static bool loaded = false;
    if (! loaded)
    {
        loaded = true;
        if (auto* s = settings()) { c.out = s->getValue ("out"); c.in = s->getValue ("in"); c.dev = s->getIntValue ("dev", 0); c.remote = s->getBoolValue ("remote", true); c.wasOpen = s->getBoolValue ("wasOpen", false); c.followPage = s->getBoolValue ("followPage", true); c.menuStart = s->getIntValue ("menuStart", 0); c.directMenu = s->getBoolValue ("directMenu", true); }
    }
    return c;
}
void saveCfg()
{
    auto& c = cfg();
    if (auto* s = settings()) { s->setValue ("out", c.out); s->setValue ("in", c.in); s->setValue ("dev", c.dev); s->setValue ("remote", c.remote); s->setValue ("wasOpen", c.wasOpen); s->setValue ("followPage", c.followPage); s->setValue ("menuStart", c.menuStart); s->setValue ("directMenu", c.directMenu); s->saveIfNeeded(); }
}

// Remote controller window after the RC-760 (Gadget Factory, Docs/Referenz_RC760): every front panel key of the S-760 as a button and as a PC key (same assignment as the RC-760), wheel = DEC / INC, PANIC.
// Typewriter and capture of the RC-760 are not included.
struct RemotePanel : public juce::Component
{
    struct Btn { const char* text; const char* hint; sx::Key key; int x, y, w, h; bool repeat; };

    RemotePanel()
    {
        static const Btn defs[] = {
            { "MODE", "F10", sx::Key::Mode, 12, 24, 72, 36, false }, { "COMMAND", "F12", sx::Key::Command, 92, 24, 72, 36, false }, { "EXIT", "Esc / BS", sx::Key::Exit, 172, 24, 72, 36, false },
            { "MENU", "F11", sx::Key::Menu, 290, 24, 72, 36, false }, { "DEC", "PgDn", sx::Key::Dec, 400, 24, 72, 36, true }, { "INC", "PgUp", sx::Key::Inc, 480, 24, 72, 36, true },
            { "HOME", "Home", sx::Key::Home, 12, 76, 72, 36, false }, { "MARK", "Shift+Ins", sx::Key::Mark, 92, 76, 72, 36, false }, { "JUMP", "Ins", sx::Key::Jump, 172, 76, 72, 36, false },
            { "S1", "Del / Enter", sx::Key::S1, 268, 76, 72, 36, false }, { "S2", "End", sx::Key::S2, 348, 76, 72, 36, false },
            { "7", "7", sx::Key::N7, 440, 76, 52, 36, false }, { "8", "8", sx::Key::N8, 496, 76, 52, 36, false }, { "9", "9", sx::Key::N9, 552, 76, 52, 36, false },
            { "Up", "Up", sx::Key::Up, 290, 124, 72, 32, true }, { "Left", "Left", sx::Key::Left, 250, 160, 72, 32, true }, { "Right", "Right", sx::Key::Right, 330, 160, 72, 32, true }, { "Down", "Down", sx::Key::Down, 290, 196, 72, 32, true },
            { "4", "4", sx::Key::N4, 440, 120, 52, 36, false }, { "5", "5", sx::Key::N5, 496, 120, 52, 36, false }, { "6", "6", sx::Key::N6, 552, 120, 52, 36, false },
            { "1", "1", sx::Key::N1, 440, 164, 52, 36, false }, { "2", "2", sx::Key::N2, 496, 164, 52, 36, false }, { "3", "3", sx::Key::N3, 552, 164, 52, 36, false },
            { "0", "0", sx::Key::N0, 440, 208, 52, 36, false }, { "ENTER", "Shift+Enter", sx::Key::Enter, 496, 208, 108, 36, false },
            { "Perform", "Shift+F1", sx::Key::Performance, 12, 144, 72, 32, false }, { "Patch", "Shift+F2", sx::Key::Patch, 92, 144, 72, 32, false }, { "Partial", "Shift+F3", sx::Key::Partial, 172, 144, 72, 32, false },
            { "Sample", "Shift+F4", sx::Key::Sample, 12, 184, 72, 32, false }, { "Disk", "Shift+F5", sx::Key::Disk, 92, 184, 72, 32, false }, { "System", "Shift+F6", sx::Key::System, 172, 184, 72, 32, false },
            { "F1", "F1", sx::Key::F1, 12, 232, 56, 30, false }, { "F2", "F2", sx::Key::F2, 74, 232, 56, 30, false }, { "F3", "F3", sx::Key::F3, 136, 232, 56, 30, false },
            { "F4", "F4", sx::Key::F4, 198, 232, 56, 30, false }, { "F5", "F5", sx::Key::F5, 260, 232, 56, 30, false }, { "F6", "F6", sx::Key::F6, 322, 232, 56, 30, false },
            { "Page Up", "Shift+Up", sx::Key::LcdUp, 400, 262, 66, 28, false }, { "Page Left", "Shift+Left", sx::Key::LcdLeft, 472, 262, 66, 28, false },
            { "Page Right", "Shift+Right", sx::Key::LcdRight, 544, 262, 66, 28, false }, { "Page Down", "Shift+Down", sx::Key::LcdDown, 616 - 72 - 66 - 6, 294, 66, 28, false } };
        for (const auto& d : defs)
        {
            auto* b = buttons.add (new juce::TextButton (d.text));
            b->setTooltip (juce::String (d.hint));
            b->setWantsKeyboardFocus (false); b->setMouseClickGrabsKeyboardFocus (false);
            b->setBounds (d.x, d.y + 12, d.w, d.h);
            if (d.repeat) b->setRepeatSpeed (350, 90);
            const sx::Key k = d.key;
            b->onClick = [this, k] { send (k, 1); };
            addAndMakeVisible (b);
        }
        for (auto* c : { (juce::Component*) &devLbl, (juce::Component*) &devBox, (juce::Component*) &wheelBtn, (juce::Component*) &panicBtn, (juce::Component*) &status })
        { addAndMakeVisible (c); c->setWantsKeyboardFocus (false); }
        devLbl.setText ("Device ID", juce::dontSendNotification);
        for (int i = 0; i < 32; ++i) devBox.addItem (juce::String (i), i + 1);
        devBox.setSelectedItemIndex (link760().session.deviceId & 31, juce::dontSendNotification);
        devBox.onChange = [this] { const int d = devBox.getSelectedItemIndex(); link760().session.deviceId = d; cfg().dev = d; saveCfg(); };
        wheelBtn.setButtonText ("Wheel = INC / DEC (Ctrl+W)"); wheelBtn.setToggleState (false, juce::dontSendNotification);
        panicBtn.setButtonText ("PANIC (F9)"); panicBtn.onClick = [] { link760().panic(); };
        panicBtn.setMouseClickGrabsKeyboardFocus (false);
        devLbl.setBounds (12, 276, 70, 24); devBox.setBounds (84, 276, 60, 24); wheelBtn.setBounds (160, 276, 230, 24); panicBtn.setBounds (12, 308, 120, 26);
        status.setBounds (144, 308, 450, 26); status.setText ("S-760 front panel as MIDI remote (like the RC-760). Needs: link open, Exclusive RX = On.", juce::dontSendNotification);
        setWantsKeyboardFocus (true);
        setSize (632, 346);
    }

    void send (sx::Key k, int times)
    {
        auto& L = link760();
        if (! L.isOpen()) { status.setText ("open the MIDI link first (Options > S-760 MIDI link)", juce::dontSendNotification); return; }
        for (int i = 0; i < times; ++i) { L.session.pressKey (k); if (i + 1 < times) juce::Thread::sleep (25); }
        status.setText (juce::String (sx::keyName (k)) + (times > 1 ? " x" + juce::String (times) : juce::String()), juce::dontSendNotification);
    }

    bool keyPressed (const juce::KeyPress& kp) override                 // same assignment as the RC-760
    {
        const int c = kp.getKeyCode(); const auto m = kp.getModifiers();
        const bool sh = m.isShiftDown(), ctl = m.isCtrlDown() || m.isCommandDown();
        if (ctl && (c == 'W' || c == 'w')) { wheelBtn.setToggleState (! wheelBtn.getToggleState(), juce::dontSendNotification); return true; }
        if (c == juce::KeyPress::F9Key) { link760().panic(); status.setText ("PANIC", juce::dontSendNotification); return true; }
        if (c >= juce::KeyPress::F1Key && c <= juce::KeyPress::F6Key)
        {
            const int n = c - juce::KeyPress::F1Key;
            static const sx::Key menus[6] = { sx::Key::Performance, sx::Key::Patch, sx::Key::Partial, sx::Key::Sample, sx::Key::Disk, sx::Key::System };
            static const sx::Key fk[6] = { sx::Key::F1, sx::Key::F2, sx::Key::F3, sx::Key::F4, sx::Key::F5, sx::Key::F6 };
            send (sh ? menus[n] : fk[n], 1); return true;
        }
        if (c == juce::KeyPress::F10Key) { send (sx::Key::Mode, 1); return true; }
        if (c == juce::KeyPress::F11Key) { send (sx::Key::Menu, 1); return true; }
        if (c == juce::KeyPress::F12Key) { send (sx::Key::Command, 1); return true; }
        if (c == juce::KeyPress::escapeKey || c == juce::KeyPress::backspaceKey) { send (sx::Key::Exit, 1); return true; }
        if (c == juce::KeyPress::homeKey) { send (sx::Key::Home, 1); return true; }
        if (c == juce::KeyPress::insertKey) { send (sh ? sx::Key::Mark : sx::Key::Jump, 1); return true; }
        if (c == juce::KeyPress::deleteKey) { send (sx::Key::S1, 1); return true; }
        if (c == juce::KeyPress::returnKey) { send (sh ? sx::Key::Enter : sx::Key::S1, 1); return true; }
        if (c == juce::KeyPress::endKey) { send (sx::Key::S2, 1); return true; }
        if (c == juce::KeyPress::pageDownKey || c == juce::KeyPress::pageUpKey) { send (c == juce::KeyPress::pageUpKey ? sx::Key::Inc : sx::Key::Dec, ctl && sh ? 4 : sh ? 2 : 1); return true; }
        if (c == juce::KeyPress::upKey)    { send (sh ? sx::Key::LcdUp : sx::Key::Up, 1); return true; }
        if (c == juce::KeyPress::downKey)  { send (sh ? sx::Key::LcdDown : sx::Key::Down, 1); return true; }
        if (c == juce::KeyPress::leftKey)  { send (sh ? sx::Key::LcdLeft : sx::Key::Left, 1); return true; }
        if (c == juce::KeyPress::rightKey) { send (sh ? sx::Key::LcdRight : sx::Key::Right, 1); return true; }
        static const sx::Key num[10] = { sx::Key::N0, sx::Key::N1, sx::Key::N2, sx::Key::N3, sx::Key::N4, sx::Key::N5, sx::Key::N6, sx::Key::N7, sx::Key::N8, sx::Key::N9 };
        if (c >= '0' && c <= '9' && ! sh && ! ctl) { send (num[c - '0'], 1); return true; }
        if (c >= juce::KeyPress::numberPad0 && c <= juce::KeyPress::numberPad9) { send (num[c - juce::KeyPress::numberPad0], 1); return true; }
        return false;
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (! wheelBtn.getToggleState() || w.deltaY == 0.0f) return;
        send (w.deltaY > 0 ? sx::Key::Inc : sx::Key::Dec, e.mods.isCtrlDown() && e.mods.isShiftDown() ? 4 : e.mods.isShiftDown() ? 2 : 1);
    }

    void visibilityChanged() override { if (isShowing()) juce::Timer::callAfterDelay (200, [sp = juce::Component::SafePointer<RemotePanel> (this)] { if (sp != nullptr) sp->grabKeyboardFocus(); }); }

    juce::OwnedArray<juce::TextButton> buttons;
    juce::Label devLbl, status; juce::ComboBox devBox; juce::ToggleButton wheelBtn; juce::TextButton panicBtn;
};

struct Panel : public juce::Component, private juce::Timer
{
    Panel (s760::Ui& u, std::function<void()> r) : ui (u), refresh (std::move (r))
    {
        auto& L = link760();
        outBox.addItemList (MidiLink760::outputNames(), 1); inBox.addItemList (MidiLink760::inputNames(), 1);
        auto& c = cfg();
        { const int io = MidiLink760::outputNames().indexOf (c.out), ii = MidiLink760::inputNames().indexOf (c.in);       // the stored ports (the first entry is only the fallback)
          outBox.setSelectedItemIndex (io >= 0 ? io : 0, juce::dontSendNotification); inBox.setSelectedItemIndex (ii >= 0 ? ii : 0, juce::dontSendNotification); }
        for (int i = 0; i < 32; ++i) devBox.addItem (juce::String (i), i + 1);
        devBox.setSelectedItemIndex (L.isOpen() ? (L.session.deviceId & 31) : (c.dev & 31), juce::dontSendNotification);
        remoteBtn.setToggleState (L.remote, juce::dontSendNotification); wavesBtn.setToggleState (false, juce::dontSendNotification);
        for (auto* c : { (juce::Component*) &outLbl, (juce::Component*) &inLbl, (juce::Component*) &devLbl, (juce::Component*) &outBox, (juce::Component*) &inBox, (juce::Component*) &devBox,
                         (juce::Component*) &openBtn, (juce::Component*) &remoteBtn, (juce::Component*) &wavesBtn, (juce::Component*) &pullBtn, (juce::Component*) &pushBtn, (juce::Component*) &panicBtn, (juce::Component*) &followBtn, (juce::Component*) &directBtn, (juce::Component*) &startLbl, (juce::Component*) &startBox, (juce::Component*) &resyncBtn, (juce::Component*) &remotePanelBtn, (juce::Component*) &scanBtn, (juce::Component*) &testNoteBtn, (juce::Component*) &testReadBtn, (juce::Component*) &logView, (juce::Component*) &status })
            addAndMakeVisible (c);
        outLbl.setText ("MIDI out", juce::dontSendNotification); inLbl.setText ("MIDI in", juce::dontSendNotification); devLbl.setText ("Device ID (0-31)", juce::dontSendNotification);
        status.setText (L.isOpen() ? "open" : "closed", juce::dontSendNotification);
        openBtn.setButtonText (L.isOpen() ? "Close" : "Open");
        remoteBtn.setButtonText ("Remote: panel keys to the S-760"); wavesBtn.setButtonText ("including waves (Sample Dump)");
        pullBtn.setButtonText ("Pull volume from S-760"); pushBtn.setButtonText ("Push volume to S-760"); panicBtn.setButtonText ("Panic (all notes off)");
        openBtn.onClick = [this] { toggleOpen(); };
        remoteBtn.onClick = [this] { link760().remote = remoteBtn.getToggleState(); cfg().remote = remoteBtn.getToggleState(); saveCfg(); };
        outBox.onChange = [this] { store(); }; inBox.onChange = [this] { store(); }; devBox.onChange = [this] { store(); };
        panicBtn.onClick = [] { link760().panic(); };
        testNoteBtn.setButtonText ("Test 1: play note C4 on channel 1 (MIDI out reaches the unit?)"); testReadBtn.setButtonText ("Test 2: read volume name (SysEx both ways?)");
        logView.setMultiLine (true); logView.setReadOnly (true); logView.setScrollbarsShown (true); logView.setFont (juce::Font (juce::FontOptions (11.0f)));
        followBtn.setButtonText ("Page changes of the emulator also switch the S-760"); followBtn.setToggleState (cfg().followPage, juce::dontSendNotification);
        followBtn.onClick = [this] { cfg().followPage = followBtn.getToggleState(); saveCfg(); };
        directBtn.setButtonText ("Open the page menu with the direct menu keys (otherwise MODE, F-key, MENU)"); directBtn.setToggleState (cfg().directMenu, juce::dontSendNotification);
        directBtn.onClick = [this] { cfg().directMenu = directBtn.getToggleState(); saveCfg(); };
        startLbl.setText ("Cursor in the page menu starts", juce::dontSendNotification);
        startBox.addItem ("at the top", 1); startBox.addItem ("on the entry we opened last", 2); startBox.addItem ("unknown: press Up first (menu stops at the top)", 3);
        startBox.setSelectedItemIndex (juce::jlimit (0, 2, cfg().menuStart), juce::dontSendNotification);
        startBox.onChange = [this] { cfg().menuStart = startBox.getSelectedItemIndex(); saveCfg(); };
        resyncBtn.setButtonText ("Resync: the S-760 shows the same page as the emulator now");
        resyncBtn.onClick = [this] { navResync760 (ui); status.setText ("position of the unit set to the page of the emulator", juce::dontSendNotification); };
        remotePanelBtn.setButtonText ("Remote controller window (RC-760 style) ...");
        remotePanelBtn.onClick = [] { showRemotePanel760(); };
        scanBtn.setButtonText ("Test 3: find the Device ID (asks IDs 0-31)");
        scanBtn.onClick = [this] { scanIds(); };
        testNoteBtn.onClick = [this] { testNote(); };
        testReadBtn.onClick = [this] { testRead(); };
        pullBtn.onClick = [this] { pull(); };
        pushBtn.onClick = [this] { push(); };
        setSize (520, 770);
        startTimerHz (5);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (12); const int h = 26, g = 6;
        auto row = [&] { auto a = r.removeFromTop (h); r.removeFromTop (g); return a; };
        { auto a = row(); outLbl.setBounds (a.removeFromLeft (120)); outBox.setBounds (a); }
        { auto a = row(); inLbl.setBounds (a.removeFromLeft (120)); inBox.setBounds (a); }
        { auto a = row(); devLbl.setBounds (a.removeFromLeft (120)); devBox.setBounds (a.removeFromLeft (80)); }
        openBtn.setBounds (row().removeFromLeft (120)); remoteBtn.setBounds (row()); wavesBtn.setBounds (row());
        pullBtn.setBounds (row()); pushBtn.setBounds (row()); panicBtn.setBounds (row()); followBtn.setBounds (row()); directBtn.setBounds (row()); { auto a = row(); startLbl.setBounds (a.removeFromLeft (190)); startBox.setBounds (a); } resyncBtn.setBounds (row()); remotePanelBtn.setBounds (row()); testNoteBtn.setBounds (row()); testReadBtn.setBounds (row()); scanBtn.setBounds (row());
        status.setBounds (r.removeFromTop (34)); logView.setBounds (r);
    }

    void store()                                                  // remember the choice; an open link follows it
    {
        auto& c = cfg(); c.out = outBox.getText(); c.in = inBox.getText(); c.dev = devBox.getSelectedItemIndex(); saveCfg();
        auto& L = link760();
        if (L.isOpen() && ! L.busy()) { L.open (c.out, c.in, c.dev); status.setText (L.isOpen() ? juce::String ("open") : juce::String ("error: ") + juce::String (L.lastError), juce::dontSendNotification); openBtn.setButtonText (L.isOpen() ? "Close" : "Open"); }
    }

    void toggleOpen()
    {
        auto& L = link760();
        if (L.isOpen()) { L.close(); }
        else if (! L.open (outBox.getText(), inBox.getText(), devBox.getSelectedItemIndex())) { status.setText ("error: " + juce::String (L.lastError), juce::dontSendNotification); return; }
        cfg().wasOpen = L.isOpen(); saveCfg();
        openBtn.setButtonText (L.isOpen() ? "Close" : "Open"); status.setText (L.isOpen() ? (L.lastError.empty() ? juce::String ("open") : "open - " + juce::String (L.lastError)) : juce::String ("closed"), juce::dontSendNotification);
    }

    void testNote()                                               // audible check: does MIDI out reach the S-760 at all? (needs a part on channel 1 with a patch)
    {
        auto& L = link760(); if (! L.isOpen()) { status.setText ("open the link first", juce::dontSendNotification); return; }
        L.sendRaw ({ 0x90, 60, 100 });
        juce::Timer::callAfterDelay (500, [] { link760().sendRaw ({ 0x80, 60, 0 }); });
        status.setText ("note C4 sent on channel 1: do you hear it? (Perform Play, a part on channel 1 with a patch; no sound = MIDI cable / interface / channel)", juce::dontSendNotification);
    }

    void testRead()                                               // RQ1 of the volume name (address 00 00 00 00, 32 bytes): needs the answer of the unit
    {
        auto& L = link760(); if (! L.isOpen()) { status.setText ("open the link first", juce::dontSendNotification); return; }
        status.setText ("asking the S-760 for the volume name ...", juce::dontSendNotification);
        auto name = std::make_shared<std::string>();
        L.job ([&L, name] (std::string& err)
        {
            sx::Bytes b; if (! L.session.read (0, 32, b, err)) return false;
            *name = sx::unpackName (b.data(), 16); return true;
        },
        [sp = juce::Component::SafePointer<Panel> (this), name] (bool ok, std::string e)
        {
            if (sp == nullptr) return;
            sp->status.setText (ok ? juce::String ("OK: the S-760 answers, volume name: \"") + juce::String (*name) + "\""
                                   : juce::String ("no answer: ") + juce::String (e) + "  -  check: System > MIDI: Exclusive RX = On, Device ID = " + juce::String (link760().session.deviceId)
                                     + ", unit in Perform Play (not Disk / Sample / Quick Load) and not playing, MIDI in/out cables not swapped",
                               juce::dontSendNotification);
        });
    }

    void scanIds()                                                // asks the volume name with every Device ID: the unit answers only to its own
    {
        auto& L = link760(); if (! L.isOpen()) { status.setText ("open the link first", juce::dontSendNotification); return; }
        status.setText ("asking Device ID 0 - 31 ...", juce::dontSendNotification);
        const int keep = L.session.deviceId;
        auto found = std::make_shared<int> (-1);
        L.job ([&L, found, keep] (std::string&)
        {
            const int oldTimeout = L.session.timeoutMs; L.session.timeoutMs = 350;
            for (int d = 0; d < 32 && *found < 0; ++d)
            {
                L.session.deviceId = d; sx::Bytes b; std::string e;
                if (L.session.read (0, 32, b, e)) *found = d;
            }
            L.session.timeoutMs = oldTimeout; L.session.deviceId = keep;
            return true;
        },
        [sp = juce::Component::SafePointer<Panel> (this), found] (bool, std::string)
        {
            if (sp == nullptr) return;
            if (*found >= 0) { sp->devBox.setSelectedItemIndex (*found, juce::sendNotification); sp->status.setText ("the S-760 answers on Device ID " + juce::String (*found) + " (selected)", juce::dontSendNotification); }
            else sp->status.setText ("no Device ID answered: Exclusive RX = Off, unit not in a mode that receives, MIDI in of the unit not connected to this output, or the unit's answer does not reach MIDI in here", juce::dontSendNotification);
        });
    }

    void pull()
    {
        auto& L = link760(); if (! L.isOpen()) { status.setText ("open the link first", juce::dontSendNotification); return; }
        const bool waves = wavesBtn.getToggleState(); auto result = std::make_shared<s760::Floppy>(); auto pcms = std::make_shared<std::vector<s760::DiskVolume::Smp>>();
        status.setText ("reading ...", juce::dontSendNotification);
        L.job ([&L, waves, result, pcms] (std::string& err)
        {
            sx::VolumeOptions o; if (! sx::pullVolume (L.session, *result, o, err)) return false;
            if (waves && ! result->volumes.empty())
            {
                *pcms = result->volumes[0].samples;
                for (size_t i = 0; i < pcms->size(); ++i) { std::string e2; if (! sx::pullWave (L.session, (int) i, (*pcms)[i], e2)) { err = "sample " + std::to_string (i + 1) + ": " + e2; return false; } }
            }
            return true;
        },
        [sp = juce::Component::SafePointer<Panel> (this), result, pcms, waves] (bool ok, std::string e)
        {
            if (sp == nullptr) return;
            auto* self = sp.getComponent();
            if (! ok) { self->status.setText ("failed: " + juce::String (e), juce::dontSendNotification); return; }
            self->ui.setFloppy ("S-760 (MIDI)", result->bytes);
            if (waves) if (auto* m = self->ui.memoryEdit()) for (size_t i = 0; i < pcms->size() && i < m->samples.size(); ++i) { const auto& w = (*pcms)[i]; auto& d = m->samples[i]; d.pcm = w.pcm; d.words = w.words; d.blocks = w.blocks; d.sec = w.sec; d.complete = true; }
            self->status.setText ("volume read", juce::dontSendNotification); if (self->refresh) self->refresh();
        });
    }

    void push()
    {
        auto& L = link760(); if (! L.isOpen()) { status.setText ("open the link first", juce::dontSendNotification); return; }
        const auto* m = ui.memoryView(); if (! ui.hasFloppy() || m == nullptr) { status.setText ("no volume loaded", juce::dontSendNotification); return; }
        const bool waves = wavesBtn.getToggleState(); auto img = std::make_shared<std::vector<uint8_t>> (sx::imageWithEdits (ui.floppyView(), *m)); auto smp = std::make_shared<std::vector<s760::DiskVolume::Smp>> (m->samples);
        status.setText ("sending ...", juce::dontSendNotification);
        L.job ([&L, waves, img, smp] (std::string& err)
        {
            sx::VolumeOptions o; if (! sx::pushVolume (L.session, *img, o, err)) return false;
            if (waves) for (size_t i = 0; i < smp->size(); ++i) if (! (*smp)[i].pcm.empty()) { std::string e2; if (! sx::pushWave (L.session, (int) i, (*smp)[i], e2)) { err = "sample " + std::to_string (i + 1) + ": " + e2; return false; } }
            return true;
        },
        [sp = juce::Component::SafePointer<Panel> (this)] (bool ok, std::string e) { if (sp != nullptr) sp->status.setText (ok ? juce::String ("volume sent") : juce::String ("failed: ") + juce::String (e), juce::dontSendNotification); });
    }

    void timerCallback() override
    {
        auto& L = link760();
        if (L.busy() && L.total > 0) status.setText ("transfer " + juce::String ((long) L.done) + " / " + juce::String ((long) L.total), juce::dontSendNotification);
        const auto lg = juce::String (L.session.logText());                           // what went out (TX) and what came back (RX), hex
        if (lg != lastLog) { lastLog = lg; logView.setText (lg, false); logView.moveCaretToEnd(); }
    }

    s760::Ui& ui; std::function<void()> refresh;
    juce::Label outLbl, inLbl, devLbl, status; juce::ComboBox outBox, inBox, devBox; juce::TextEditor logView; juce::String lastLog;
    juce::TextButton openBtn, pullBtn, pushBtn, panicBtn, remotePanelBtn, testNoteBtn, testReadBtn, scanBtn; juce::ToggleButton remoteBtn, wavesBtn, followBtn, directBtn; juce::Label startLbl; juce::ComboBox startBox; juce::TextButton resyncBtn;
};
}

void showRemotePanel760()
{
    juce::DialogWindow::LaunchOptions o;
    o.content.setOwned (new RemotePanel());
    o.dialogTitle = "S-760 remote controller";
    o.dialogBackgroundColour = juce::Colour (0xff202428);
    o.escapeKeyTriggersCloseButton = false; o.useNativeTitleBar = true; o.resizable = false;
    o.launchAsync();
}

namespace
{
enum NavAct { NavNone, NavOpenMenu, NavSelect, NavClose, NavFull };
void navJob (int act, int actTab, int item, int from, bool direct, int ups)
{
    static const sx::Key modeKey[6] = { sx::Key::F1, sx::Key::F2, sx::Key::F3, sx::Key::F4, sx::Key::F5, sx::Key::F6 };
    static const sx::Key menuKey[6] = { sx::Key::Performance, sx::Key::Patch, sx::Key::Partial, sx::Key::Sample, sx::Key::Disk, sx::Key::System };      // RC-760 "direct menu" keys
    auto& L = link760();
    L.job ([&L, act, actTab, item, from, direct, ups] (std::string&)
    {
        auto press = [&L] (sx::Key k, int waitMs) { L.session.pressKey (k); L.session.sleepMs (waitMs); };
        if (act == NavClose) { press (sx::Key::Exit, 300); return true; }
        if (act == NavOpenMenu || act == NavFull)
        {
            if (direct) press (menuKey[actTab], 700);                                   // the page menu of that mode directly (RC-760: Shift+F1-F6)
            else
            {
                press (sx::Key::Mode, 500);                                             // Mode Menu
                press (modeKey[actTab], 600);                                           // the mode (opens its last display)
                press (sx::Key::Menu, 500);                                             // menu of the displays of that mode
            }
        }
        if (act == NavSelect || act == NavFull)
        {
            for (int i = 0; i < ups; ++i) press (sx::Key::Up, 80);                      // unknown start: up against the top (when the menu stops there); as many presses as the menu has entries - 1
            for (int i = from; i < item; ++i) press (sx::Key::Down, 120);
            for (int i = from; i > item; --i) press (sx::Key::Up, 120);
            press (sx::Key::S1, 300);                                                   // S1/DEC (Open)
        }
        return true;
    }, nullptr);
}
}

void navSync760 (s760::Ui& ui)                                    // the real S-760 follows the menus and pages of the emulator (panel keys)
{
    // Owner's manual p. 7-6 "Opening a mode display": page menu of the mode, cursor to the entry, S1/DEC (Open); EXIT = back
    static std::string lastPage; static bool wasOn = false, lastOpen = false, devMenu = false, asking = false; static int lastTab = -1, devTab = -1;
    auto& L = link760();
    const bool on = L.isOpen() && L.remote && cfg().followPage;
    if (! on) { wasOn = false; devMenu = false; return; }
    const std::string now = ui.page();
    int tab = -1; const bool open = ui.tabMenuOpen (tab);
    if (! wasOn || lastPage.empty()) { wasOn = true; lastPage = now; lastOpen = open; lastTab = tab; devMenu = false; return; }      // start: the current state is the base (nothing is sent)
    if (L.busy() || asking) return;                                                     // the change stays for the next call
    const bool pageChanged = now != lastPage;
    int ptab = 0, item = 0, count = 0; const bool inMenu = s760::Ui::menuPos (now, ptab, item, count);
    int act = NavNone, actTab = 0;
    if (open && (! lastOpen || tab != lastTab)) { act = NavOpenMenu; actTab = tab; }    // tab clicked: the menu of that mode opens (on the unit too)
    else if (! open && lastOpen)                                                        // the menu closed in the emulator
    {
        if (pageChanged && inMenu) { act = devMenu && devTab == ptab ? NavSelect : NavFull; actTab = ptab; }
        else if (devMenu) act = NavClose;                                               // click on the background / no entry chosen: EXIT
    }
    else if (pageChanged && ! open && inMenu) { act = NavFull; actTab = ptab; }         // page changed without a menu we saw (jump, disk load ...)
    lastPage = now; lastOpen = open; lastTab = tab;
    if (act == NavNone) return;
    const int ms = cfg().menuStart;
    const int from = ms == 1 ? navShown[actTab] : 0;
    const int ups = ms == 2 ? std::max (0, s760::Ui::menuItems (actTab) - 1) : 0;
    const bool direct = cfg().directMenu;
    const bool wasDevMenu = devMenu;
    if (act == NavClose) devMenu = false;
    else if (act == NavOpenMenu) { devMenu = true; devTab = actTab; }
    else { devMenu = false; navShown[actTab] = item; }

    // The unit does not receive MIDI in Quick Load (manual: Exclusive data is received in Performance mode "except the Quick Load page"): once there, no key reaches it any more. Ask first.
    if ((act == NavSelect || act == NavFull) && (now == "QuickLoad" || now == "QLoadSel"))
    {
        asking = true;
        juce::AlertWindow::showAsync (juce::MessageBoxOptions::makeOptionsOkCancel (juce::MessageBoxIconType::WarningIcon, "Quick Load on the S-760",
            "The S-760 does not receive MIDI in the Quick Load display. If it goes there, it can no longer be controlled from here (EXIT / page changes) until you leave the page on the unit itself.\n\nOpen Quick Load on the S-760 as well?",
            "Open it", "Stay"),
            [act, actTab, item, from, direct, ups, wasDevMenu] (int result)
            {
                asking = false;
                if (result == 1) navJob (act, actTab, item, from, direct, ups);
                else if (act == NavSelect || wasDevMenu) navJob (NavClose, actTab, item, from, direct, ups);         // closes the page menu that is open on the unit
            });
        return;
    }
    navJob (act, actTab, item, from, direct, ups);
}

namespace
{
void navResync760 (s760::Ui& ui)
{
    int tab = 0, item = 0, count = 0;
    if (s760::Ui::menuPos (ui.page(), tab, item, count)) navShown[tab] = item;
}
}

void liveSync760 (s760::Ui& ui)
{
    static sx::LiveSync ls; static bool wasOn = false;
    auto& L = link760();
    const bool on = L.isOpen() && L.remote;
    if (! on) { if (wasOn) ls.reset(); wasOn = false; return; }
    wasOn = true;
    navSync760 (ui);
    const auto* m = ui.memoryView();
    if (! ui.hasFloppy() || m == nullptr) { ls.reset(); return; }
    if (L.busy()) return;                                         // a pull / push / earlier writes are running: the difference stays for the next call
    const auto w = ls.diff (sx::imageWithEdits (ui.floppyView(), *m));
    if (w.empty()) return;
    L.job ([&L, w] (std::string& err)
    {
        for (const auto& x : w) { if (! L.session.write (x.addr, x.data, err)) return false; L.session.sleepMs (L.session.gapMs); }
        return true;
    }, nullptr);
}

void initMidiLink760()                                        // program start: restores Remote and, when the link was open when the program ended, opens it again
{
    auto& c = cfg(); auto& L = link760(); L.remote = c.remote;
    if (c.wasOpen && c.out.isNotEmpty() && ! L.isOpen()) L.open (c.out, c.in, c.dev);
}

void showMidiLink760 (s760::Ui& ui, std::function<void()> refresh)
{
    juce::DialogWindow::LaunchOptions o;
    o.content.setOwned (new Panel (ui, std::move (refresh)));
    o.dialogTitle = "S-760 MIDI link (SysEx)";
    o.dialogBackgroundColour = juce::Colour (0xff202428);
    o.escapeKeyTriggersCloseButton = true; o.useNativeTitleBar = true; o.resizable = false;
    o.launchAsync();
}
}
