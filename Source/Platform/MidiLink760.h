#pragma once
// MIDI ports to a real S-760 (JUCE): SysEx session, front panel remote, sample dump. Prepared, NOT yet compiled with JUCE / tested against hardware.
#include "../Midi760/Sysex760.h"
#include <juce_audio_devices/juce_audio_devices.h>
#include <atomic>
#include <memory>
#include <thread>

namespace s760
{
class MidiLink760 : private juce::MidiInputCallback
{
public:
    MidiLink760();
    ~MidiLink760() override;
    sx::Session session;

    static juce::StringArray outputNames();
    static juce::StringArray inputNames();
    bool open (const juce::String& outName, const juce::String& inName, int deviceId);
    void close();
    bool isOpen() const { return out != nullptr; }
    std::string lastError;

    // remote: front panel keys (no answer from the unit), raw messages (everything the emulator sends is passed through here)
    void pressKey (sx::Key k) { if (remote) session.pressKey (k); }
    void pressKeyCode (int code) { if (remote) session.pressKey ((sx::Key) code); }
    void sendRaw (const sx::Bytes& m);
    void panic();
    std::atomic<bool> remote { true };                  // false: the link is connected but nothing is forwarded

    // background jobs (one at a time); done() runs on the message thread
    bool busy() const { return running; }
    void job (std::function<bool (std::string&)> fn, std::function<void (bool, std::string)> done);
    void abort() { session.cancel(); }
    std::atomic<long> done { 0 }, total { 0 };

private:
    void handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage&) override;
    std::unique_ptr<juce::MidiOutput> out;
    std::unique_ptr<juce::MidiInput> in;
    std::thread worker;
    std::atomic<bool> running { false };
};
}
