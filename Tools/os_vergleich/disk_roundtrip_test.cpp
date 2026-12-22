#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
#include "Source/Screen760/S760Disk.h"
using namespace s760;
int main (int, char** argv) { int bad = 0;
 for (int a = 1; argv[a]; ++a) { std::ifstream f (argv[a], std::ios::binary); std::vector<uint8_t> B ((std::istreambuf_iterator<char> (f)), {});
  Floppy df; if (! parseFloppy ("X.OUT", B, df) || df.volumes.empty()) continue; auto d = B; patchPartials (df.volumes[0], d); patchCommon (df.volumes[0], d, df.volumes[0].patchInfo.size());
  size_t n = 0; for (size_t i = 0; i < d.size(); ++i) if (d[i] != B[i]) { if (n < 5) std::printf ("%s diff at 0x%zx %02x->%02x\n", argv[a], i, B[i], d[i]); ++n; } bad += n > 0; }
 std::printf ("roundtrip: %d images changed\n", bad); }
