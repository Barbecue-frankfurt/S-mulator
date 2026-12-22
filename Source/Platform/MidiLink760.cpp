#include "MidiLink760.h"

namespace s760
{
MidiLink760::MidiLink760()
{
    session.send = [this] (const uint8_t* p, size_t n)
    {
        if (! out || n == 0) return;
        if (p[0] == 0xf0) { if (n >= 2) out->sendMessageNow (juce::MidiMessage::createSysExMessage (p + 1, (int) n - 2)); }   // JUCE adds F0/F7
        else out->sendMessageNow (juce::MidiMessage (p, (int) n));                                                        // short message (note, controller, ...)
    };
    session.progress = [this] (long d, long t) { done = d; if (t) total = t; };
}
MidiLink760::~MidiLink760() { close(); }

juce::StringArray MidiLink760::outputNames() { juce::StringArray s; for (auto& d : juce::MidiOutput::getAvailableDevices()) s.add (d.name); return s; }
juce::StringArray MidiLink760::inputNames()  { juce::StringArray s; for (auto& d : juce::MidiInput::getAvailableDevices()) s.add (d.name); return s; }

bool MidiLink760::open (const juce::String& outName, const juce::String& inName, int deviceId)
{
    close();
    session.deviceId = deviceId & 31;
    for (auto& d : juce::MidiOutput::getAvailableDevices()) if (d.name == outName) out = juce::MidiOutput::openDevice (d.identifier);
    for (auto& d : juce::MidiInput::getAvailableDevices()) if (d.name == inName) { in = juce::MidiInput::openDevice (d.identifier, this); if (in) in->start(); }
    if (! out) { lastError = "MIDI output not found"; return false; }
    lastError.clear();
    if (! in) lastError = "no MIDI input selected / found: the unit cannot answer (only sending works)";       // warning only, the link stays open
    return true;
}

void MidiLink760::close()
{
    session.cancel();
    if (worker.joinable()) worker.join();
    if (in) in->stop();
    in.reset(); out.reset(); running = false;
}

void MidiLink760::handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage& m)
{
    if (! m.isSysEx()) return;
    std::vector<uint8_t> v { 0xf0 };
    v.insert (v.end(), m.getSysExData(), m.getSysExData() + m.getSysExDataSize());
    v.push_back (0xf7);
    session.receive (v.data(), v.size());
}

void MidiLink760::sendRaw (const sx::Bytes& m)
{
    if (! out || m.empty()) return;
    if (m[0] == 0xf0) { session.sendMessage (m); return; }
    for (size_t i = 0; i < m.size();) { const size_t n = (m[i] >= 0xc0 && m[i] < 0xe0) ? 2 : 3; if (i + n > m.size()) break; session.sendMessage (sx::Bytes (m.begin() + (long) i, m.begin() + (long) (i + n))); i += n; }
}

void MidiLink760::panic() { sendRaw (sx::panic()); }

void MidiLink760::job (std::function<bool (std::string&)> fn, std::function<void (bool, std::string)> cb)
{
    if (running || ! isOpen()) { if (cb) cb (false, "not ready"); return; }
    if (worker.joinable()) worker.join();
    running = true; done = 0; total = 0;
    worker = std::thread ([this, fn, cb]
    {
        std::string err; const bool ok = fn (err);
        running = false;
        juce::MessageManager::callAsync ([cb, ok, err] { if (cb) cb (ok, err); });
    });
}
}
