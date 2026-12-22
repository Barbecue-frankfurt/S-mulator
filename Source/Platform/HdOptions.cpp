#include "HdOptions.h"
#include "../Screen/App.h"
#include "../Data/HdImage.h"
#include "../Screen760/RolandHd.h"

namespace s5
{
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
        o.applicationName = "S-mulator";
        o.filenameSuffix = ".hd.settings";
        o.osxLibrarySubFolder = "Application Support";
       #if JUCE_LINUX || JUCE_BSD
        o.folderName = "~/.config";
       #else
        o.folderName = "";
       #endif
        props.setStorageParameters (o);
    }
    return props.getUserSettings();
}

void saveSettings()
{
    auto& a = App::get();
    if (auto* f = settings())
    {
        for (int i = 0; i < 7; ++i) f->setValue ("hd" + juce::String (i), juce::String (a.hdDev[i].ok ? a.hdDev[i].path : std::string()));
        f->setValue ("cd", a.cdId);
        for (int i = 0; i < 7; ++i) f->setValue ("hd760_" + juce::String (i), juce::String::fromUTF8 (a.hd760[i].path.c_str()));
        f->setValue ("cd760", a.cd760Id);
        f->setValue ("cdIso", juce::String::fromUTF8 (a.cdDisc[0].path.c_str()));                       // disk 1 (older settings had only this one)
        for (int i = 1; i < 6; ++i) f->setValue ("cdIso" + juce::String (i + 1), juce::String::fromUTF8 (a.cdDisc[i].path.c_str()));
        f->setValue ("cdDisc", a.cdSel);
        f->saveIfNeeded();
    }
}

bool writeRangeImpl (const std::string& path, size_t offset, const uint8_t* data, size_t n)
{
    juce::File f (juce::String::fromUTF8 (path.c_str()));
    if (! f.existsAsFile()) return false;
    juce::FileOutputStream fos (f);
    if (fos.failedToOpen() || ! fos.setPosition ((juce::int64) offset)) return false;
    if (! fos.write (data, n)) return false; fos.flush(); return true;
}

bool readRangeImpl (const std::string& path, uint64_t offset, size_t n, uint8_t* dst)
{
    juce::File f (juce::String::fromUTF8 (path.c_str()));
    juce::FileInputStream in (f);
    if (in.failedToOpen() || ! in.setPosition ((juce::int64) offset)) return false;
    return in.read (dst, (int) n) == (int) n;
}

uint64_t fileSizeImpl (const std::string& path)
{
    juce::File f (juce::String::fromUTF8 (path.c_str()));
    return f.existsAsFile() ? (uint64_t) f.getSize() : 0;
}

bool readPathImpl (const std::string& path, std::vector<uint8_t>& out)
{
    juce::File f (juce::String::fromUTF8 (path.c_str()));
    juce::MemoryBlock mb;
    if (! f.existsAsFile() || ! f.loadFileAsData (mb)) return false;
    out.assign ((const uint8_t*) mb.getData(), (const uint8_t*) mb.getData() + mb.getSize());
    return true;
}

bool writeBlankImage (const juce::File& f, int mb, std::string& err)
{
    const auto v = data::HdImage::makeBlank (mb);
    if (f.existsAsFile() && ! f.deleteFile()) { err = "Cannot replace the file"; return false; }
    juce::FileOutputStream fos (f);
    if (fos.failedToOpen()) { err = "Cannot create the file"; return false; }
    constexpr size_t chunk = 1 << 20;
    for (size_t off = 0; off < v.size(); off += chunk)
        if (! fos.write (v.data() + off, std::min (chunk, v.size() - off))) { err = "Disk full?"; return false; }
    fos.flush();
    return true;
}

std::unique_ptr<juce::FileChooser> createChooser;

bool writeBlank760 (const juce::File& f, int mb, const std::string& name, std::string& err)     // S-760 image: measured head + zeros up to the size (user 18.12.)
{
    const uint64_t total = (uint64_t) mb << 20;
    const auto head = s760::RolandHd::blankHead (total, name);
    if (f.existsAsFile() && ! f.deleteFile()) { err = "Cannot replace the file"; return false; }
    juce::FileOutputStream fos (f);
    if (fos.failedToOpen()) { err = "Cannot create the file"; return false; }
    if (! fos.write (head.data(), head.size())) { err = "Disk full?"; return false; }
    std::vector<char> zero ((size_t) 1 << 20, 0);
    for (uint64_t off = head.size(); off < total; off += zero.size())
        if (! fos.write (zero.data(), (size_t) std::min<uint64_t> (zero.size(), total - off))) { err = "Disk full?"; return false; }
    fos.flush();
    return true;
}

// ---------------------------------------------------------------------------------------------------------------
class HdOptionsComponent : public juce::Component              // two separate SCSI chains (user 14.12. 16:07): S-550 (hard disks + CD-5) and S-760 (hard disks + CD-ROM with ISO)
{
public:
    HdOptionsComponent()
    {
        auto head = [this] (juce::Label& l, const char* t) { l.setText (t, juce::dontSendNotification); l.setFont (juce::Font (juce::FontOptions (15.0f)).boldened()); l.setColour (juce::Label::textColourId, juce::Colour (0xff8fd0ff)); addAndMakeVisible (l); };
        head (h550, "S-550   (SCSI)");
        head (h760, "S-760   (SCSI)");
        for (int k = 0; k < 2; ++k)
            for (int i = 0; i < 7; ++i)
            {
                auto& r = rows[k][i];
                r.id.setText ("ID " + juce::String (i), juce::dontSendNotification);
                r.name.setJustificationType (juce::Justification::centredLeft);
                r.choose.setButtonText ("Choose ...");
                r.remove.setButtonText ("Remove");
                r.choose.onClick = [this, k, i] { choose (k, i); };
                r.remove.onClick = [this, k, i] { if (k == 0) App::get().hdDetach (i); else App::get().hd760Detach (i); refresh(); };
                addAndMakeVisible (r.id); addAndMakeVisible (r.name); addAndMakeVisible (r.choose); addAndMakeVisible (r.remove);
            }
        id7.setText ("ID 7   S-550 (fixed)", juce::dontSendNotification);
        id7b.setText ("ID 7   S-760 (fixed)", juce::dontSendNotification);
        for (auto* l : { &id7, &id7b }) { l->setColour (juce::Label::textColourId, juce::Colours::grey); addAndMakeVisible (l); }
        cdLabel.setText ("CD-5 CD-ROM", juce::dontSendNotification);
        cd760Label.setText ("CD-ROM", juce::dontSendNotification);
        for (auto* c : { &cd, &cd760 }) { c->addItem ("not connected", 1); for (int i = 0; i < 7; ++i) c->addItem ("ID " + juce::String (i), 2 + i); }
        cd.onChange = [this] { std::string err; if (! App::get().setCdId (cd.getSelectedId() - 2, err)) status.setText (err, juce::dontSendNotification); refresh(); };
        cd760.onChange = [this] { std::string err; if (! App::get().setCd760Id (cd760.getSelectedId() - 2, err)) status.setText (err, juce::dontSendNotification); refresh(); };
        for (int i = 0; i < 6; ++i) disc.addItem ("Disk " + juce::String (i + 1), 1 + i);           // six-disk changer: the ISO goes into this slot, "[n]" in Select Drive switches
        disc.onChange = [this] { App::get().cdSelect (disc.getSelectedId() - 1); refresh(); };
        addAndMakeVisible (disc);
        isoBtn.setButtonText ("Choose ISO ...");
        isoBtn.onClick = [this] { chooseIso(); };
        ejectBtn.setButtonText ("Eject");
        ejectBtn.onClick = [this] { App::get().cdEject(); refresh(); };
        isoName.setJustificationType (juce::Justification::centredLeft);
        note.setText ("S-550: works with the hard disk of the highest ID; the CD-5 and every hard disk need their own ID.", juce::dontSendNotification);
        note760.setText ("S-760: hard disks are listed in the drive list (their format is not read yet); the CD-ROM ISO (Akai S1000/S3000) is read by Disk > Convert Load.", juce::dontSendNotification);
        for (auto* l : { &note, &note760 }) { l->setFont (juce::Font (juce::FontOptions (12.0f))); l->setColour (juce::Label::textColourId, juce::Colours::grey); addAndMakeVisible (l); }
        status.setColour (juce::Label::textColourId, juce::Colours::orange);
        createBtn.setButtonText ("Create Hard disk Image ...");
        createBtn.onClick = [] { showCreateHdImage(); };
        for (auto* c : std::initializer_list<juce::Component*> { &cdLabel, &cd, &cd760Label, &cd760, &isoBtn, &ejectBtn, &isoName, &status, &createBtn }) addAndMakeVisible (c);
        setSize (680, 2 * (26 + 7 * 28 + 24 + 32 + 34) + 24 + 30 + 40);
        refresh();
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (16, 10);
        for (int k = 0; k < 2; ++k)
        {
            (k == 0 ? h550 : h760).setBounds (r.removeFromTop (26));
            for (int i = 0; i < 7; ++i)
            {
                auto line = r.removeFromTop (28);
                rows[k][i].id.setBounds (line.removeFromLeft (52));
                rows[k][i].remove.setBounds (line.removeFromRight (80).reduced (2));
                rows[k][i].choose.setBounds (line.removeFromRight (100).reduced (2));
                rows[k][i].name.setBounds (line);
            }
            (k == 0 ? id7 : id7b).setBounds (r.removeFromTop (24));
            auto l = r.removeFromTop (32);
            if (k == 0) { cdLabel.setBounds (l.removeFromLeft (120)); cd.setBounds (l.removeFromLeft (160).reduced (0, 2)); }
            else
            {
                cd760Label.setBounds (l.removeFromLeft (120)); cd760.setBounds (l.removeFromLeft (160).reduced (0, 2));
                ejectBtn.setBounds (l.removeFromRight (70).reduced (2));
                isoBtn.setBounds (l.removeFromRight (110).reduced (2));
                disc.setBounds (l.removeFromRight (90).reduced (2));
                isoName.setBounds (l.reduced (6, 0));
            }
            (k == 0 ? note : note760).setBounds (r.removeFromTop (34));
        }
        status.setBounds (r.removeFromTop (24));
        r.removeFromTop (6);
        createBtn.setBounds (r.removeFromTop (30).removeFromLeft (220));
    }

private:
    struct Row { juce::Label id, name; juce::TextButton choose, remove; };

    void choose (int k, int i)
    {
        chooser = std::make_unique<juce::FileChooser> ((k == 0 ? "S-550" : "S-760") + juce::String (" hard disk image for ID ") + juce::String (i), lastDir, "*");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this, k, i, alive = juce::Component::SafePointer<juce::Component> (this)] (const juce::FileChooser& fc)
                              {
                                  if (alive == nullptr) return;
                                  const auto f = fc.getResult();
                                  if (f == juce::File()) return;
                                  lastDir = f.getParentDirectory();
                                  std::string err;
                                  const bool ok = k == 0 ? App::get().hdAttach (i, f.getFullPathName().toStdString(), err) : App::get().hd760Attach (i, f.getFullPathName().toStdString(), err);
                                  status.setText (ok ? juce::String() : juce::String (err), juce::dontSendNotification);
                                  refresh();
                              });
    }

    void chooseIso()                                                   // CD-ROM image (ISO of an Akai S1000/S3000 CD) of the S-760 CD-ROM drive
    {
        chooser = std::make_unique<juce::FileChooser> ("S-760 CD-ROM image (ISO)", lastDir, "*");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this, alive = juce::Component::SafePointer<juce::Component> (this)] (const juce::FileChooser& fc)
                              {
                                  if (alive == nullptr) return;
                                  const auto f = fc.getResult();
                                  if (f == juce::File()) return;
                                  lastDir = f.getParentDirectory();
                                  std::string err;
                                  status.setText (App::get().cdInsert (f.getFullPathName().toStdString(), err) ? juce::String() : juce::String (err), juce::dontSendNotification);
                                  refresh();
                              });
    }

    void refresh()
    {
        auto& a = App::get();
        for (int i = 0; i < 7; ++i)                                    // S-550
        {
            const auto& d = a.hdDev[i];
            const bool used = i == a.cdId;
            auto& r = rows[0][i];
            r.name.setText (d.ok ? juce::String (d.name) + ".IMG   (" + juce::String (d.areas) + " areas)" + (i == a.hdActiveId ? "   - active" : "")
                                 : (used ? juce::String ("CD-5") : juce::String ("-- no hard disk --")), juce::dontSendNotification);
            r.name.setColour (juce::Label::textColourId, d.ok ? juce::Colours::white : juce::Colours::grey);
            r.choose.setEnabled (! used);
            r.remove.setEnabled (d.ok);
        }
        cd.setSelectedId (a.cdId < 0 ? 1 : 2 + a.cdId, juce::dontSendNotification);
        for (int i = 0; i < 7; ++i) cd.setItemEnabled (2 + i, ! a.hdDev[i].ok);
        for (int i = 0; i < 7; ++i)                                    // S-760
        {
            const auto& d = a.hd760[i];
            const bool used = i == a.cd760Id, ok = ! d.path.empty();
            auto& r = rows[1][i];
            r.name.setText (ok ? juce::String::fromUTF8 (d.name.c_str()) + "   (" + juce::String ((double) d.size / 1048576.0, 1) + " MB)"
                               : (used ? juce::String ("CD-ROM") : juce::String ("-- no hard disk --")), juce::dontSendNotification);
            r.name.setColour (juce::Label::textColourId, ok ? juce::Colours::white : juce::Colours::grey);
            r.choose.setEnabled (! used);
            r.remove.setEnabled (ok);
        }
        cd760.setSelectedId (a.cd760Id < 0 ? 1 : 2 + a.cd760Id, juce::dontSendNotification);
        for (int i = 0; i < 7; ++i) cd760.setItemEnabled (2 + i, a.hd760[i].path.empty());
        disc.setSelectedId (1 + a.cdSel, juce::dontSendNotification);
        isoName.setText (a.cdPath.empty() ? juce::String ("-- no disc --") : juce::String::fromUTF8 (a.cdName.c_str()), juce::dontSendNotification);
        ejectBtn.setEnabled (! a.cdPath.empty());
    }

    Row rows[2][7];
    juce::Label h550, h760, id7, id7b, cdLabel, cd760Label, note, note760, status;
    juce::TextButton createBtn, isoBtn, ejectBtn;
    juce::Label isoName;
    juce::ComboBox cd, cd760, disc;
    juce::File lastDir { juce::File::getSpecialLocation (juce::File::userDesktopDirectory) };
    std::unique_ptr<juce::FileChooser> chooser;
};
}

void initHdSettings()
{
    auto& a = App::get();
    a.readPath = readPathImpl;
    a.readRange = readRangeImpl;
    a.fileSize = fileSizeImpl;
    a.writeRange = writeRangeImpl;
    a.hdConfigChanged = saveSettings;
    if (auto* f = settings())
    {
        std::string err;
        const int cdv = f->getIntValue ("cd", -1);
        const auto iso = f->getValue ("cdIso");                            // read before anything is attached (attaching saves the settings)
        juce::String isoN[6]; isoN[0] = iso; for (int i = 1; i < 6; ++i) isoN[i] = f->getValue ("cdIso" + juce::String (i + 1));
        const int discSel = juce::jlimit (0, 5, f->getIntValue ("cdDisc", 0));
        int cd760 = f->getIntValue ("cd760", -2);
        if (cd760 == -2) cd760 = iso.isNotEmpty() ? cdv : -1;                 // older settings: the ISO hung on the CD-5 ID
        juce::String hd760[7]; for (int i = 0; i < 7; ++i) hd760[i] = f->getValue ("hd760_" + juce::String (i));
        for (int i = 0; i < 7; ++i)
        {
            const auto p = f->getValue ("hd" + juce::String (i));
            if (p.isNotEmpty()) a.hdAttach (i, p.toStdString(), err);
        }
        if (cdv >= 0 && cdv <= 6) a.setCdId (cdv, err);
        for (int i = 0; i < 7; ++i) if (hd760[i].isNotEmpty()) a.hd760Attach (i, hd760[i].toStdString(), err);
        if (cd760 >= 0 && cd760 <= 6) a.setCd760Id (cd760, err);
        for (int i = 0; i < 6; ++i) if (isoN[i].isNotEmpty()) { a.cdSel = i; a.cdInsert (isoN[i].toStdString(), err); }
        a.cdSelect (discSel);
    }
}

int storedDisplayScale() { if (auto* f = settings()) return juce::jlimit (1, 2, f->getIntValue ("scale", 2)); return 2; }
void storeDisplayScale (int v) { if (auto* f = settings()) { f->setValue ("scale", v); f->saveIfNeeded(); } }

void showHdOptions()
{
    juce::DialogWindow::LaunchOptions o;
    o.content.setOwned (new HdOptionsComponent());
    o.dialogTitle = "Hard disk images (SCSI)";
    o.dialogBackgroundColour = juce::Colour (0xff202428);
    o.escapeKeyTriggersCloseButton = true;
    o.useNativeTitleBar = true;
    o.resizable = false;
    o.launchAsync();
}

void showCreateHdImage()
{
    auto* w = new juce::AlertWindow ("Create Hard disk Image",
                                     "A new, formatted image (empty areas H11 - H88). It can be used at once: Load, Save and Setup work with it.",
                                     juce::MessageBoxIconType::NoIcon);
    w->addComboBox ("size", { "20 MB   (16 areas)", "40 MB   (32 areas)", "60 MB   (48 areas)", "80 MB   (64 areas)" }, "Size");
    juce::StringArray ids { "do not attach" };
    for (int i = 0; i < 7; ++i) ids.add ("SCSI ID " + juce::String (i));
    w->addComboBox ("id", ids, "Attach to");
    w->getComboBoxComponent ("size")->setSelectedItemIndex (3);
    w->addButton ("Create ...", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([w] (int r)
    {
        if (r != 1) return;
        const int mb = 20 * (w->getComboBoxComponent ("size")->getSelectedItemIndex() + 1);
        const int id = w->getComboBoxComponent ("id")->getSelectedItemIndex() - 1;
        createChooser = std::make_unique<juce::FileChooser> ("Save the new hard disk image",
                            juce::File::getSpecialLocation (juce::File::userDesktopDirectory).getChildFile ("HardDisk_" + juce::String (mb) + "MB.img"), "*.img");
        createChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                                    [mb, id] (const juce::FileChooser& fc)
                                    {
                                        auto f = fc.getResult();
                                        if (f == juce::File()) return;
                                        if (f.getFileExtension().isEmpty()) f = f.withFileExtension ("img");
                                        std::string err;
                                        juce::String msg;
                                        if (! writeBlankImage (f, mb, err)) msg = "Could not create the image: " + juce::String (err);
                                        else
                                        {
                                            msg = juce::String (mb) + " MB image created:\n" + f.getFullPathName();
                                            if (id >= 0)
                                            {
                                                if (App::get().hdAttach (id, f.getFullPathName().toStdString(), err)) msg += "\n\nAttached to SCSI ID " + juce::String (id) + ".";
                                                else msg += "\n\nNot attached: " + juce::String (err);
                                            }
                                        }
                                        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Create Hard disk Image", msg);
                                    });
    }), true);
}

void showCreateHdImage760()     // Options > Create HD Image 760 (user 18.12.): empty S-760 hard disk, layout of the empty 650 MB images; more than about 606 MB is not used by the S-760
{
    static const int kMb[5] = { 40, 100, 250, 500, 600 };
    auto* w = new juce::AlertWindow ("Create HD Image 760",
                                     "A new, empty S-760 hard disk image (no OS). Load and Disk Save work with it.",
                                     juce::MessageBoxIconType::NoIcon);
    w->addComboBox ("size", { "40 MB", "100 MB", "250 MB", "500 MB", "600 MB" }, "Size");
    w->addTextEditor ("name", "S760 HD", "Disk name (12)");
    juce::StringArray ids { "do not attach" };
    for (int i = 0; i < 7; ++i) ids.add ("SCSI ID " + juce::String (i));
    w->addComboBox ("id", ids, "Attach to");
    w->getComboBoxComponent ("size")->setSelectedItemIndex (2);
    w->addButton ("Create ...", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([w] (int r)
    {
        if (r != 1) return;
        const int mb = kMb[juce::jlimit (0, 4, w->getComboBoxComponent ("size")->getSelectedItemIndex())];
        const int id = w->getComboBoxComponent ("id")->getSelectedItemIndex() - 1;
        std::string name = w->getTextEditorContents ("name").toStdString();
        for (auto& c : name) if ((unsigned char) c < 32 || (unsigned char) c > 126) c = ' ';
        if (name.size() > 12) name.resize (12);
        createChooser = std::make_unique<juce::FileChooser> ("Save the new S-760 hard disk image",
                            juce::File::getSpecialLocation (juce::File::userDesktopDirectory).getChildFile ("S760_HD_" + juce::String (mb) + "MB.img"), "*.img");
        createChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                                    [mb, id, name] (const juce::FileChooser& fc)
                                    {
                                        auto f = fc.getResult();
                                        if (f == juce::File()) return;
                                        if (f.getFileExtension().isEmpty()) f = f.withFileExtension ("img");
                                        std::string err;
                                        juce::String msg;
                                        if (! writeBlank760 (f, mb, name, err)) msg = "Could not create the image: " + juce::String (err);
                                        else
                                        {
                                            msg = juce::String (mb) + " MB S-760 image created:\n" + f.getFullPathName();
                                            if (id >= 0)
                                            {
                                                if (App::get().hd760Attach (id, f.getFullPathName().toStdString(), err)) msg += "\n\nAttached to S-760 SCSI ID " + juce::String (id) + ".";
                                                else msg += "\n\nNot attached: " + juce::String (err);
                                            }
                                        }
                                        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Create HD Image 760", msg);
                                    });
    }), true);
}
}
