#include <functional>
#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <fstream>
#include <iterator>
#include <cstdio>
#define private public
#include "Source/Screen760/S760Ui.h"
#undef private
using namespace s760;
int main(){ std::ifstream f ("Docs/Testdisketten/L701_1.OUT", std::ios::binary); std::vector<uint8_t> B((std::istreambuf_iterator<char> (f)), {});
 for (const char* pg : {"TimeStretch","Truncate","LoopSmooth"}) for (int w=0;w<2;++w) { Ui u; u.setFloppy ("L701_1.OUT", B); u.memVol = u.floppy.volumes[0]; u.memLoaded = true; u.smpTarget = 0; u.setPage (pg);
  bool ls = std::string(pg)=="LoopSmooth";
  if (w) { if (ls) u.lsWide = true; else { u.mouseDown (560, 180, -1); u.mouseUp(); } }
  for (int y=100;y<160 && !(ls?u.qlFit():u.tsHas);y+=2){ u.mouseMove (150, y); u.mouseDown (150, y, 1); u.mouseMove (260, y); u.mouseUp(); }
  int bx=-1,by=-1; for (int y=100;y<195&&bx<0;++y) for (int x=400;x<640;++x){int sd; if(u.scrollAt(x,y,sd)&&sd==1){bx=x;by=y;break;}}
  long a0 = ls?u.qlAa:u.tsAa; std::printf("%s w%d has %d box %d,%d qlGraph %d: ",pg,w,ls?u.qlFit():u.tsHas,bx,by,u.qlGraph);
  u.mouseMove(bx,by); int hd=u.holdDir(bx,by,1); u.mouseDown(bx,by,1); long a1=ls?u.qlAa:u.tsAa;
  for(int i=0;i<5;++i){u.wheel(bx,by,hd*4); std::printf("%ld ",ls?u.qlAa:u.tsAa);} u.mouseUp(); std::printf(" (start %ld after click %ld)\n",a0,a1);}
}
