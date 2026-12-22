#pragma once
// Roland S-760 / S-770 hard disk and CD-ROM images (read only): volume list and Load of a volume into a DiskVolume.
// Layout measured on 14.12. on "L-CDP-02 Guitar & Bass Vol 1" (Roland CD-ROM, SYS-772 HardDisk Sys 1.04) and on blank S-760 hard disks (System 2.24):
//   0x004 "S770 MR25A", 0x020 system text, 0x100 disk name "ID0:Guitar&Bass " (16), 0x110 u32 (capacity in 512-byte sectors?),
//   0x114 u16 volumes, 0x116 performances, 0x118 patches, 0x11a partials, 0x11c samples.
//   0x0a0800 catalog, 0x20 bytes per entry: name 16, +0x10 type (0x40 volume, 0x41 perf, 0x42 patch, 0x43 partial, 0x44 sample), sample entries: +0x1c u16 first wave block, +0x1e u16 blocks;
//            the catalog of each type starts at 0xa0800 (vol), 0xa1800 (perf), 0xa5800 (patch), 0xad800 (partial), 0xcd800 (sample), in record order.
//   0x10d800 volumes (0x100: name, +0x20 u16 performance numbers, 0xffff = end)
//   0x115800 performances (0x200: like the floppy record, +0x100 u16 patch of the 16 parts)
//   0x155800 patches (0x200: like the floppy record, +0x100 u16 partial of the 88 keys, 0xffff = none)
//   0x1d5800 partials (0x80, as on the floppy, u16 sample numbers are global)
//   0x255800 samples (0x30 each, one after the other, fields as on the floppy)
//   0x2b1000 wave memory: block n (4608 words, 16 bit LE) at 0x2b1000 + n * 9216 (sample 1 of the CD starts at block 2).
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include <utility>
#include "S760Disk.h"

namespace s760
{
struct RolandHd
{
    using Reader = std::function<bool (uint64_t offset, size_t n, uint8_t* dst)>;
    Reader read; uint64_t size = 0;
    std::string label;                                  // 12 characters after "IDn:"
    int nVol = 0, nPerf = 0, nPatch = 0, nPartial = 0, nSample = 0;
    double freeSec = 0;
    struct Vol { std::string id, name; double sec = 0; };
    std::vector<Vol> vols;
    struct Tables { std::vector<uint8_t> vol, perf, patch, part, smp, cat; } tab;   // the records (a few hundred KB)

    bool open (Reader r, uint64_t bytes);              // false: no S-760/S-770 hard disk / CD
    bool loadVolume (int v, DiskVolume& out, bool waves = true) const;
    // Disk Load with a Target (item 59, manual Advanced p.3-70): tg 1 Pfom 2 Pach 3 Prtl 4 Samp (with the lower levels), 5 PrPM 6 PaPM 7 PfPM (only the item)
    bool loadItems (int tg, const std::vector<int>& items, DiskVolume& out, bool waves = true) const;
    const std::vector<std::pair<std::string, double>>& items (int tg) const;      // names and seconds of all items of the target (cached)
    mutable std::vector<std::pair<std::string, double>> itemCache[8]; mutable bool itemCached[8] = {};     // the volume with its performances, patches, partials and samples (renumbered)
    // Disk Save (18.12., model measured on a real S-760, Docs/HD_Schreibformat.md)
    using Writer = std::function<bool (uint64_t offset, const uint8_t* data, size_t n)>;
    struct SaveReq { int target = 0; std::vector<int> items; std::string id; int sameName = -1; };   // target 0 Volm 1 Pfom 2 Pach 3 Prtl 4 Samp; items: marked (memory numbers); id: 3 letters or "" (Thr); sameName -1 only count, 0 overwrite, 1 skip
    struct SaveResult { int same[5] = {}, written[5] = {}; bool asked = false; std::vector<std::string> names[5]; int freeBlocks = 0; std::string error; };
    bool save (const DiskVolume& v, const SaveReq& rq, const Writer& w, SaveResult& res) const;    // writes with w; afterwards open() again
    // a new, empty S-760 hard disk image (Options > Create HD Image 760, user 18.12.): the first bytes up to the end of the reserved blocks;
    // the file is then filled with zeros up to fileBytes. Layout measured on the empty 650 MB images (Docs/HD_Schreibformat.md); no OS (GUESS).
    static std::vector<uint8_t> blankHead (uint64_t fileBytes, const std::string& name);
};
}
