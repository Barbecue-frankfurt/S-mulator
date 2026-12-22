#pragma once
// S-760 sampling: records the host audio input (stereo) into memory, then renders the finished take to the sampling rate / EQ / gain of the
// Sampling page.  No JUCE dependency.  feed() runs on the audio thread, everything else on the screen thread.
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace s760
{
struct RecCfg
{
    bool stereo = true;
    double secs = 1.0;                 // sampling time
    double preSec = 0.0;               // pre-trigger length (Auto / Manual)
    int trigType = 0;                  // 0 OneWay, 1 Auto, 2 Manual, 3 Prev
    int trigSrc = 0;                   // 0 Level, 1 MIDI (OneWay / Auto)
    int thr = 0;                       // threshold 0-127 (0: starts at once)
};

struct EqCfg { bool on = false; double hf = 6000, hg = 0, lf = 120, lg = 0; };

class Recorder
{
public:
    enum State { Idle = 0, Armed = 1, Wait = 2, Rec = 3, Done = 4 };
    struct Take { std::vector<float> ch[2]; int n = 0; double hostRate = 44100.0; bool stereo = true; int marks[2] = { -1, -1 }, nMarks = 0; };

    // ---- screen thread
    std::string arm (const RecCfg& cfg, double hostRate);       // Ready: "" or an error text; the pre-trigger ring runs from now on
    void start();                                               // F1 Start
    void mark();                                                // F2 Mark (while recording, two at most)
    void stop();                                                // F3 Stop: what has been recorded stays valid
    void cancel();                                              // Cancel / Exit: the take is discarded
    int state() const { return st.load (std::memory_order_acquire); }
    double elapsedSec() const { return rate > 0 ? got.load (std::memory_order_relaxed) / rate : 0.0; }
    int marks() const { return nMarks.load(); }
    bool take (Take& out);                                      // state Done: hands over the recording and goes Idle
    float levelL() const { return pkL.load (std::memory_order_relaxed); }
    float levelR() const { return pkR.load (std::memory_order_relaxed); }
    std::atomic<bool> monitor { false };                        // MonOn: the input is sent to the output (host side)
    static int lit (float peak);                                // 0..16 dots of the level indicator (dB scale over 48 dB)

    // ---- audio thread
    void feed (const float* l, const float* r, int n, double hostRate);
    void midiTrigger() { midiFlag.store (true, std::memory_order_relaxed); }

private:
    std::atomic<int> st { Idle };
    std::atomic<bool> startReq { false }, stopReq { false }, markReq { false }, midiFlag { false };
    std::atomic<float> pkL { 0.f }, pkR { 0.f };
    std::atomic<int> got { 0 }, nMarks { 0 };
    RecCfg cfg;
    double rate = 44100.0;
    int preN = 0, maxN = 0, want = 0, target = 0, ringFill = 0, ringW = 0, ringN = 0;
    float thrLin = 0.f;
    int marksAt[2] = { -1, -1 };
    std::vector<int16_t> data[2], ring[2];
    void beginRecording();                                      // ring -> start of the data, state Rec
};

// Renders one channel of a take: EQ (high / low shelf), gain, rate conversion, 16 bit.  peak = absolute maximum after processing (for Normalize).
std::vector<float> renderChannel (const std::vector<float>& in, double hostRate, double targetRate, const EqCfg& eq, double gainDb);
}
