#pragma once
// Options > "S-760 MIDI link ...": ports, Device ID, front panel remote, volume pull / push (SysEx) and waves (Sample Dump). Not yet compiled with JUCE.
#include "../Screen760/S760Ui.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
namespace s760
{
class MidiLink760;
MidiLink760& link760();                                       // the one link of the program
void initMidiLink760();                                        // restores the stored settings (call once at start)
void showRemotePanel760();                                      // front panel of the S-760 as a window (buttons + PC keys like the RC-760)
void liveSync760 (s760::Ui& ui);                               // call a few times per second: edits of the emulator (TVF, TVA, loops, patch ...) go to the open, remote S-760 as small DT1 writes
void showMidiLink760 (s760::Ui& ui, std::function<void()> refresh);   // opens the dialog; refresh() re-renders the screen after a pull
}
