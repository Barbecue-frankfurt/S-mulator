#pragma once
// Akai S1000 / S3000 CD-ROM and hard disk images (read only), for the S-760 Convert Load [A] page.  No JUCE dependency.
// The format follows public documentation (libgig / libakai Akai.cpp + Akai.h, H. Ohsaki "S3000 format", Paul Kellett adisk4):
//   blocks of 8192 bytes, little endian; a partition starts with its size in blocks (u16); up to 9 partitions (A-I) one after the other.
//   partition + 0xCA: 100 volume entries of 16 bytes (name 12 AKAI chars, type u16 1 = S1000 / 3 = S3000, start block u16).
//   partition + 0x70A: FAT, one u16 per block (next block of a file).
//   volume start block: file entries of 24 bytes (name 12, type at 16 ('p' program, 's' sample; S3000 + 0x80), size u24 at 17, start block u16 at 20).
//   sample: header 150 bytes (S1000) / 192 (S3000), id 3; program: 150 / 192 bytes per record, id 1, keygroups (id 2) follow.
// Nothing of this was checked against a real disk in this project (no image available): see Docs/HD_Notizen.md 14.12.
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "S760Disk.h"

namespace s760
{
struct AkaiDisk
{
    using Reader = std::function<bool (uint64_t offset, size_t n, uint8_t* dst)>;
    struct File { std::string name; int type = 0; long size = 0; int start = 0; };      // type: 'p' / 's' (without the S3000 bit)
    struct Volume { std::string name; int type = 0; int start = 0; std::vector<File> files; bool read = false; };
    struct Partition { uint64_t offset = 0; int blocks = 0; std::vector<Volume> vols; };

    Reader read;
    uint64_t size = 0;
    std::vector<Partition> parts;

    bool open (Reader r, uint64_t bytes);                          // false: no Akai partition at the start of the image
    bool listFiles (int part, int vol);                            // reads the file entries of a volume (once)
    bool readFile (int part, const File& f, std::vector<uint8_t>& out) const;
    static std::string akaiName (const uint8_t* p, int n = 12);    // AKAI character set -> ASCII, trailing blanks removed

    // Convert Load: the marked programs (indices into vols[vol].files) become patches / partials / samples of `out` (appended with appendVolume by the caller).
    // Returns the number of programs converted; err says why nothing was converted.
    int convertPrograms (int part, int vol, const std::vector<int>& fileIdx, DiskVolume& out, std::string& err);
};
}
