#include "ScreenEditor.h"
#include "App.h"
#include "../Platform/JuceFiles.h"
#include "../Platform/MacFloppy.h"
#include "../Platform/HdOptions.h"
#include "../Version.h"
#include "../Platform/MidiLinkUi.h"
#include "../Platform/MidiLink760Ui.h"
#include "../Platform/MidiLink760.h"

namespace
{
// Replace the in-memory services by the real ones the first time an editor opens.
void installServices()
{
    static bool done = false;
    if (done) return;
    done = true;
    auto& a = s5::App::get();
    a.files = std::make_unique<s5::JuceFiles>();
    a.drive = std::make_unique<s5::MacFloppy>();
    s5::initMidiLink();
    s760::initMidiLink760();
    s5::initHdSettings();                      // hard disk images of the SCSI IDs (Options menu)
}
}

// ---- non-volatile S-760 internal memory (user 12.12.): what was loaded is kept over a restart; only Load with "clear memory" replaces it
static juce::File memoryFile760()
{
   #if JUCE_MAC
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Application Support").getChildFile ("S-mulator").getChildFile ("S760_Memory.s7m");
   #else
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("S-mulator").getChildFile ("S760_Memory.s7m");
   #endif
}

void S5ScreenEditor::saveMemory760 (bool onlyIfChanged)
{
    if (inHost) return;                                                    // user 12.12.: only the Standalone uses the file; in Cubase every project keeps its own memory (later, with the project)
    if (! ui760.memPersistent()) return;                                   // nothing loaded yet: an older file stays as it is
    const uint64_t st = ui760.memStamp();
    if (onlyIfChanged && st == memStamp760) return;
    const auto img = ui760.memoryImage();
    if (img.empty()) return;
    const auto f = memoryFile760();
    f.getParentDirectory().createDirectory();
    juce::TemporaryFile tmp (f);                                            // written completely first, then swapped in: a crash never leaves half a file
    if (tmp.getFile().replaceWithData (img.data(), img.size()) && tmp.overwriteTargetFileWithTemporary()) memStamp760 = st;
}

void S5ScreenEditor::loadMemory760()
{
    if (inHost) return;                                                    // plug-in: never the Standalone's file (projects stay separate)
    const auto f = memoryFile760();
    if (! f.existsAsFile()) return;
    juce::MemoryBlock mb;
    if (! f.loadFileAsData (mb)) return;
    const std::vector<uint8_t> img ((const uint8_t*) mb.getData(), (const uint8_t*) mb.getData() + mb.getSize());
    if (ui760.restoreMemory (img)) memStamp760 = ui760.memStamp();
}

S5ScreenEditor::S5ScreenEditor (S5Processor& p)
    : juce::AudioProcessorEditor (&p), processor (p)
{
    installServices();
    ui.setPage ("Standard");
    addAndMakeVisible (screenView);
    ui760.rec = &s5::App::get().rec760; ui760.hostRateHz = s5::App::get().hostRate;      // S-760 Sampling records the host input
    ui760.externalPointer = true;                                  // the window draws the pointer cross (reaches into the black frame)
    screenView.setScale (s5::storedDisplayScale());
    inHost = processor.wrapperType != juce::AudioProcessor::wrapperType_Standalone;
    if (inHost)                                              // plug-in in a host: no title bar of ours, so a thin strip under the screen carries the Options button
    {
        optionsBtn.setTriggeredOnMouseDown (true);
        optionsBtn.onClick = [this] { showOptionsMenu(); };
        addAndMakeVisible (optionsBtn);
        auto setup = [this] (juce::Slider& s, std::atomic<int>& v, juce::Colour c)
        {
            s.setSliderStyle (juce::Slider::LinearHorizontal);
            s.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
            s.setRange (0, 127, 1);
            s.setDoubleClickReturnValue (true, 100);
            s.setValue (v.load(), juce::dontSendNotification);
            s.setColour (juce::Slider::trackColourId, c);
            s.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff46464a));
            s.setColour (juce::Slider::thumbColourId, juce::Colour (0xfff5f5f5));
            s.onValueChange = [this, &s, &v] { v = (int) s.getValue(); repaint (0, screenView.getHeight(), getWidth(), stripHeight()); };
            addAndMakeVisible (s);
        };
        setup (recSlider, s5::App::get().recLevel, juce::Colour (0xffe63c32));
        setup (volSlider, s5::App::get().volume, juce::Colour (0xff46bee6));
    }
    setSize (screenView.getWidth(), screenView.getHeight() + stripHeight());
    setResizable (false, false);
    screenView.onMouseDown = [this] (int x, int y, int d)
    {
        if (sys760()) { const bool r = ui760.mouseDown (x, y, d); if (r) ui760.render (screenView.screen760()); return r; }
        const bool r = ui.mouseDown (x, y, d); if (r) ui.render (screenView.screen()); return r;
    };
    ui760.onPanelKey = [] (int code) { s760::link760().pressKeyCode (code); };        // function keys -> real S-760 (when the MIDI link is open and Remote is on)
    ui760.onNote = [this] (int ch, int note, bool on)                // S-760 keyboard on the screen: plays on the channel of the selected part (MIDI out / thru / sound engine)
    {
        auto& a = s5::App::get();
        const int c = juce::jlimit (0, 15, ui760.hasFloppy() ? ch : a.partCh[0] - 1);
        a.noteSet (c, note, on);
        auto& L = s760::link760();                                   // real S-760 (MIDI link open + Remote): the keyboard of the screen plays the unit as well
        if (L.isOpen() && L.remote) L.sendRaw ({ (uint8_t) ((on ? 0x90 : 0x80) | c), (uint8_t) (note & 127), (uint8_t) (on ? 100 : 0) });
    };
    ui760.onSound = [] (std::shared_ptr<const s760::DiskVolume> v)       // disk loaded -> S-760 engine
    {
        auto& a = s5::App::get();
        std::atomic_store (&a.sound760, std::move (v));
        a.soundRev760.fetch_add (1);
    };
    ui760.onPreview = [] (std::shared_ptr<const s760::PreviewCmd> c)      // Loop & Smoothing play boxes -> listening player of the S-760 engine
    {
        auto& a = s5::App::get();
        std::atomic_store (&a.preview760, std::move (c));
        a.previewRev760.fetch_add (1);
    };
    ui760.voiceCount = [] (int ch) { return s5::App::get().voices760[ch & 15].load (std::memory_order_relaxed); };      // Module Monitor
    ui760.onGlobals = [] (const s760::Globals& g)                       // master tune / level, Perform EQ, MIDI Filter -> S-760 engine
    {
        auto& a = s5::App::get();
        std::atomic_store (&a.glob760, std::shared_ptr<const s760::Globals> (std::make_shared<s760::Globals> (g)));
        a.globRev760.fetch_add (1);
    };
    ui760.onParts = [] (const s760::PartCfg* c)                          // part table -> S-760 engine
    {
        auto& a = s5::App::get();
        auto t = std::make_shared<std::array<s760::PartCfg, 16>>();
        for (int i = 0; i < 16; ++i) (*t)[(size_t) i] = c[i];
        std::atomic_store (&a.parts760, std::shared_ptr<const std::array<s760::PartCfg, 16>> (std::move (t)));
        a.partsRev760.fetch_add (1);
    };
    ui760.onMidi = [] (const uint8_t* m, int n)                      // Program Change / volume / pan of a part edited with the mouse
    {
        auto& a = s5::App::get();
        a.midiFeed (m, n);
        if (a.midiOut) a.midiOut (m, n);
        if (a.soundOut) a.soundOut (m, n);
        auto& L = s760::link760();                                   // real S-760 (MIDI link open + Remote): Program Change / volume / pan of the parts go there as well
        if (L.isOpen() && L.remote && n > 0) L.sendRaw (s760::sx::Bytes (m, m + n));
    };
    s5::App::get().midiHook = [this] (const uint8_t* m, int n) { if (ui760.midiIn (m, n)) s5::App::get().uiDirty = true; };   // host MIDI -> Perform Play parts
    ui760.heldExt = [] (int ch, int note) { return s5::App::get().held[ch & 15][note & 127] != 0; };     // MIDI in lights the keys
    ui760.onCd = []                                                  // ISO in the CD-ROM drive (Options > Hard disk images): read in parts by Convert LD[A]
    {
        s760::Ui::CdDev d; auto& a = s5::App::get();
        if (a.cd760Id >= 0) { d.id = a.cd760Id; d.disc = a.cdSel; }                               // the drive is there even without a disk ("[n]" in Select Drive)
        if (a.cd760Id >= 0 && ! a.cdPath.empty() && a.cdSize > 0 && a.readRange)                // the S-760 CD-ROM drive (Options, section S-760)
        {
            d.id = a.cd760Id; d.name = a.cdName; d.size = a.cdSize;
            d.read = [path = a.cdPath] (uint64_t off, size_t n, uint8_t* dst) { auto& ap = s5::App::get(); return ap.readRange && ap.readRange (path, off, n, dst); };
        }
        return d;
    };
    ui760.onCdDisc = [] (int n) { s5::App::get().cdSelect (n); };      // "[n]" in Select Drive: six-disk changer
    ui760.onHdWrite = [] (int id, uint64_t off, const uint8_t* data, size_t n)                 // Disk Save onto an S-760 hard disk image (18.12.): written directly into the file
    {
        auto& a = s5::App::get();
        return id >= 0 && id <= 6 && ! a.hd760[id].path.empty() && a.writeRange && a.writeRange (a.hd760[id].path, (size_t) off, data, n);
    };
    ui760.onHd = [] (int id)                                         // S-760 hard disk images (Options, section S-760), read in parts
    {
        s760::Ui::CdDev d; const auto& a = s5::App::get();
        if (id >= 0 && id <= 6 && ! a.hd760[id].path.empty() && a.readRange)
        {
            d.id = id; d.name = a.hd760[id].name; d.size = a.hd760[id].size;
            d.read = [path = a.hd760[id].path] (uint64_t off, size_t n, uint8_t* dst) { auto& ap = s5::App::get(); return ap.readRange && ap.readRange (path, off, n, dst); };
        }
        return d;
    };
    ui760.onOpenImage = [this]                                      // S-760 Load IMG: open .IMG/.OUT unchanged
    {
        s5::App::get().files->pickRaw ([this] (bool ok, const std::string& name, std::vector<uint8_t>& bytes)
        {
            if (ok) ui760.setFloppy (name, bytes); else ui760.setImageMessage (name, true);
            ui760.render (screenView.screen760()); screenView.repaint();
        });
    };
    ui760.onOpenWave = [this]                                       // S-760 Load Wave (emulator page): audio file -> sample(s) + partial + patch
    {
        s5::App::get().files->pickAudio ([this] (bool ok, const std::string& name, std::vector<uint8_t>& bytes)
        {
            std::vector<std::vector<float>> ch; double rate = 44100; std::string err;
            if (! ok) ui760.setWave (false, name, {}, 0);
            else if (! s5::App::get().files->decodeAudioCh (name, bytes, ch, rate, err)) ui760.setWave (false, err, {}, 0);
            else ui760.setWave (true, name, std::move (ch), rate);
            ui760.render (screenView.screen760()); screenView.repaint();
        });
    };
    ui760.onSaveImage = [this] (const std::string& suggested, const std::vector<uint8_t>& d)
    {
        s5::App::get().files->saveAs (suggested, d, [this] (bool ok, const std::string& n)
        {
            ui760.setImageMessage (ok ? "Saved  " + n : n, ! ok);
            ui760.render (screenView.screen760()); screenView.repaint();
        });
    };
    screenView.onMouseUp = [this] { if (sys760()) { const bool r = ui760.mouseUp(); if (r) ui760.render (screenView.screen760()); return r; } const bool r = ui.mouseUp(); if (r) ui.render (screenView.screen()); return r; };
    screenView.hidePointer = [this] { return sys760() ? ui760.hidesPointer() : ui.hidesPointer(); };
    screenView.onShift = [this] (bool b) { ui.setBig (b); };
    screenView.onHold = [this] (int x, int y, int d) { return sys760() ? ui760.holdDir (x, y, d) : ui.holdDir (x, y, d); };
    screenView.onMouseMove = [this] (int x, int y)
    {
        if (sys760()) { const bool r = ui760.mouseMove (x, y); if (r) ui760.render (screenView.screen760()); return r; }
        const bool r = ui.mouseMove (x, y); if (r) ui.render (screenView.screen()); return r;
    };
    screenView.onMouseExit = [this]
    {
        if (sys760()) { const bool r = ui760.mouseLeave(); if (r) ui760.render (screenView.screen760()); return r; }
        const bool r = ui.mouseLeave(); if (r) ui.render (screenView.screen()); return r;
    };
    screenView.wantsKeys = [this] { return sys760() ? ui760.wantsKeys() : ui.wantsKeys(); };
    screenView.onKey = [this] (int c) { if (sys760()) { const bool r = ui760.key (c | (screenView.lastKeySpecial ? 0x1000 : 0)); if (r) ui760.render (screenView.screen760()); return r; } const bool r = ui.key (c); if (r) ui.render (screenView.screen()); return r; };
    screenView.onWheel     = [this] (int x, int y, int n) { if (sys760()) { const bool r = ui760.wheel (x, y, n); if (r) ui760.render (screenView.screen760()); return r; } const bool r = ui.wheel (x, y, n); if (r) ui.render (screenView.screen()); return r; };
    ui760.onSystem = [this] (int sys) { showSystem (sys == 1); };    // start screen: click on an entry -> that system, Play page
    ui760.onMemStore = [this] { saveMemory760 (false); };            // Load finished: the internal memory is saved at once
    {   // System Backup memory of the S-760 (LD/SV SysPRM): a small text file next to the memory file; SavePRM writes it, it comes back at the start
        const auto bf = memoryFile760().getSiblingFile ("S760_SystemBackup.txt");
        ui760.onSysSave = [bf] (const std::string& t) { bf.getParentDirectory().createDirectory(); bf.replaceWithText (juce::String::fromUTF8 (t.c_str())); };
        if (bf.existsAsFile()) { ui760.sysBackup = bf.loadFileAsString().toStdString(); ui760.sysFromText (ui760.sysBackup); }
    }
    loadMemory760();                                                 // the internal memory of the last session comes back
    ui760.startBoot(); s5::App::get().sys760 = true;                 // the program starts with the S-MULATOR start screen
    redraw();
    startTimer (50);
}

S5ScreenEditor::~S5ScreenEditor()
{
    stopTimer();
    saveMemory760 (true);                                            // edits since the last save
    if (auto* par = optionsBtn.getParentComponent()) par->removeChildComponent (&optionsBtn);
    if (origOptions != nullptr) origOptions->setVisible (true);
}

// The JUCE standalone window has an "Options" button in its title bar (Audio/MIDI settings, state). Its menu cannot be extended,
// so an identical button is laid over it: its menu has the hard disk entry, and the original menu stays reachable below it.
void S5ScreenEditor::hookOptionsButton()
{
    if (hooked || ++hookTries > 60) return;
    auto* win = dynamic_cast<juce::DocumentWindow*> (getTopLevelComponent());
    if (win == nullptr) return;                              // plug-in inside a host: no title bar of ours
    for (auto* c : win->getChildren())
        if (auto* tb = dynamic_cast<juce::Button*> (c))
            if (tb != &optionsBtn && tb->getButtonText() == "Options") { origOptions = tb; break; }
    hooked = true;
    if (origOptions == nullptr) return;
    optionsBtn.setBounds (origOptions->getBounds());
    optionsBtn.setTriggeredOnMouseDown (true);
    optionsBtn.onClick = [this] { showOptionsMenu(); };
    juce::Component& base = *win;                            // addAndMakeVisible is hidden in DocumentWindow
    base.addAndMakeVisible (optionsBtn);
    origOptions->setVisible (false);
}

void S5ScreenEditor::showOptionsMenu()
{
    {
        juce::PopupMenu m;
        m.addItem (100, juce::String ("S-mulator, Stand ") + S5_BUILD, false);       // version line (not selectable)
        m.addSeparator();
        m.addItem (1, "Hard disk images (SCSI) ...");
        m.addItem (3, "Create HD Image 550 ...");
        m.addItem (10, "Create HD Image 760 ...");
        m.addItem (4, "S-550 MIDI link (SysEx) ...");
        m.addItem (9, "S-760 MIDI link (SysEx) ...");
        m.addSeparator();
        m.addItem (7, "System: S-550 screen", true, ! sys760());
        m.addItem (8, "System: S-760 screen", true, sys760());
        m.addSeparator();
        m.addItem (5, "Display 1x (small)", true, screenView.getScale() == 1);
        m.addItem (6, "Display 2x (large)", true, screenView.getScale() == 2);
        m.addSeparator();
        if (! inHost) m.addItem (2, "Audio/MIDI settings, state ...");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&optionsBtn),
                         [alive = juce::Component::SafePointer<juce::Component> (this), this] (int r)
                         {
                             if (alive == nullptr) return;
                             if (r == 1) s5::showHdOptions();
                             else if (r == 3) s5::showCreateHdImage();
                             else if (r == 10) s5::showCreateHdImage760();
                             else if (r == 4) s5::showMidiLink();
                             else if (r == 9) s760::showMidiLink760 (ui760, [this] { ui760.render (screenView.screen760()); screenView.repaint(); });
                             else if (r == 7) showSystem (false);
                             else if (r == 8) showSystem (true);
                             else if (r == 5) setDisplayScale (1);
                             else if (r == 6) setDisplayScale (2);
                             else if (r == 2 && origOptions != nullptr) origOptions->triggerClick();
                         });
    }
}

void S5ScreenEditor::setDisplayScale (int sc)
{
    if (sc == screenView.getScale()) return;
    s5::storeDisplayScale (sc);
    screenView.setScale (sc);
    setSize (screenView.getWidth(), screenView.getHeight() + stripHeight());      // the standalone window follows the editor size
    redraw();
}

void S5ScreenEditor::timerCallback()
{
    if (! inHost && ! hooked) hookOptionsButton();
    else if (! inHost && origOptions != nullptr && optionsBtn.getBounds() != origOptions->getBounds()) optionsBtn.setBounds (origOptions->getBounds());
    if (screenView.mode760Active() != sys760()) redraw();          // Change SYS was executed (S-550 page or Options menu)
    if (ui.tick (50)) redraw();
    ui760.hostRateHz = s5::App::get().hostRate;
    if (! sys760()) s5::App::get().rec760.monitor.store (false);
    if (sys760() && ui760.tick (50)) redraw();                      // Disk Save animation (formatting / working)
    if (sys760() && (++liveTick % 4) == 0) s760::liveSync760 (ui760);   // edits -> real S-760 (every 200 ms)
    if ((++memTick % 400) == 0) saveMemory760 (true);                 // every 20 s: edits of the internal memory are saved when something changed
    if (inHost && (++statTick % 10) == 0) repaint (0, screenView.getHeight(), screenView.getWidth(), stripHeight());     // statistics in the strip
}

void S5ScreenEditor::showSystem (bool on)
{
    s5::App::get().sys760 = on;
    redraw();
}

void S5ScreenEditor::redraw()
{
    screenView.setMode760 (sys760());
    const int w0 = getWidth();
    if (sys760()) ui760.render (screenView.screen760());
    else ui.render (screenView.screen());
    screenView.frameChanged();
    if (screenView.getWidth() != w0 || getHeight() != screenView.getHeight() + stripHeight()) setSize (screenView.getWidth(), screenView.getHeight() + stripHeight());      // the black frame of the S-760 screen changes the size
}

void S5ScreenEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
    if (inHost)                                                  // strip: REC LEVEL, VOLUME, CPU (aligned with the blue screen), the version is in the Options menu
    {
        const int y = screenView.getHeight(), h = stripHeight(), L = lx();
        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        g.setColour (juce::Colour (0xffebebeb));
        g.drawText ("REC LEVEL", L, y, 70, h, juce::Justification::centredLeft);
        g.drawText ("VOLUME", L + 205, y, 70, h, juce::Justification::centredLeft);
        g.setFont (12.0f);
        g.setColour (juce::Colour (0xffc8c8c8));
        g.drawText (juce::String (s5::App::get().recLevel.load()), L + 72 + 84 + 8, y, 36, h, juce::Justification::centredLeft);
        g.drawText (juce::String (s5::App::get().volume.load()), L + 277 + 84 + 8, y, 36, h, juce::Justification::centredLeft);
        g.setColour (juce::Colours::grey);
        g.drawText (juce::String::formatted ("CPU %d%%", (int) (processor.cpuAvg() * 100)), L + 410, y, 80, h, juce::Justification::centredLeft);
    }
}

void S5ScreenEditor::resized()
{
    screenView.setBounds (0, 0, screenView.getWidth(), screenView.getHeight());
    if (inHost)
    {
        const int sc = screenView.getScale(), L = lx(), R = 624 * sc + screenView.margin(), y = screenView.getHeight();
        optionsBtn.setBounds (R - 96, y + 2, 96, stripHeight() - 4);
        recSlider.setBounds (L + 72, y + 2, 84, stripHeight() - 4);
        volSlider.setBounds (L + 277, y + 2, 84, stripHeight() - 4);
    }
}
