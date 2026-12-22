#pragma once
// Volume <-> real S-760 over SysEx. The records on the wire are the disk records with every byte split into two nibbles
// (sample 0x30 -> 96, partial 0x80 -> 256, patch / performance 0x100 -> 512, volume name 16 -> 32), so the existing sound disk code (S760Disk) does all the decoding:
// pull = records -> a disk image -> parseFloppy;  push = edited disk image -> records.  Waves go by MIDI Sample Dump (the unit's volume dump has no wave data).
#include "../Screen760/S760Disk.h"
#include "Sysex760.h"

namespace s760::sx
{
struct VolumeOptions
{
    int maxPerf = 64, maxPatch = 128, maxPartial = 256, maxSample = 512;     // upper limits (the count is found by the first empty name)
    int chunk = 4;                                                            // records per request
    bool waves = false;                                                       // also transfer the wave data by Sample Dump
};

// disk image bytes <-> wire records
Bytes toWire (const uint8_t* diskRecord, size_t n);                         // each byte -> 2 nibbles
Bytes fromWire (const Bytes& wire);
size_t diskRecordOffset (const Area& a, int n);                             // offset of record n in a sound disk image (Volume: the name list at 0x180)
size_t diskRecordSize (const Area& a);                                      // bytes in the image (wire size / 2)

// image with all edits of the emulator memory (Patch Common, Partial TVF/TVA, sample loop points / key / rate / loop mode); same rule as the disk save
std::vector<uint8_t> imageWithEdits (const Floppy& f, const DiskVolume& mem);

// pull: reads Volume name, Performances, Patches, Partials, Samples (counts from the first empty name) into a new sound disk image (1.44 MB layout)
bool pullVolume (Session& s, Floppy& out, const VolumeOptions& o, std::string& err);
// push: writes the records of `image` (counts from the header) to the unit; the 256th partial is skipped (not writable by DT1)
bool pushVolume (Session& s, const std::vector<uint8_t>& image, const VolumeOptions& o, std::string& err);

// live sync: the emulator edits (TVF / TVA / loop points / patch common ... = everything imageWithEdits covers) go to the unit as small DT1 writes.
// diff() compares the new image with the last one that was sent and returns one write per changed run (nibble pairs at the wire address of the record).
struct LiveSync
{
    struct Write { uint32_t addr; Bytes data; };
    std::vector<uint8_t> last;
    bool primed = false;
    void reset() { primed = false; last.clear(); }
    // first call (or a different volume / a big change such as a disk load) only takes the image as the new baseline and returns nothing
    std::vector<Write> diff (const std::vector<uint8_t>& cur, size_t maxBytes = 4000);
};

// waves (sample number 0-based as in the emulator; the S-760 numbers its samples from 1 in the dump request? -> `firstNumber`, GUESSED 0)
bool pullWave (Session& s, int index, DiskVolume::Smp& sm, std::string& err, int firstNumber = 0);
bool pushWave (Session& s, int index, const DiskVolume::Smp& sm, std::string& err, int firstNumber = 0);
}
