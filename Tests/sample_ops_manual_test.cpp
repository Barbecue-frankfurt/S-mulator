#include <cmath>
#define private public
#define protected public
#include "Source/Screen760/S760Ui.h"
#undef private
#undef protected
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace s760;
static std::vector<uint8_t> rd(const char* p){ std::ifstream f(p,std::ios::binary); return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),std::istreambuf_iterator<char>()); }
static int fails=0;
#define CK(c) do{ if(!(c)){ std::printf("FAIL line %d: %s\n",__LINE__,#c); ++fails; } }while(0)
static void run(Ui& u){ u.opStart(u.opKind); int g=0; while(u.opSt!=0 && g++<200) u.tick(50); }
static Ui* mk(const char* page,int smp){ Ui* u=new Ui; u->setFloppy("L701_1.OUT",rd("/home/claude/S5Sampler/Docs/Testdisketten/L701_1.OUT")); u->smpTarget=smp; u->setPage(page); u->mouseMove(630,195); return u; }
int main(){
 { Ui& u=*mk("RateConvert",5); auto& m=u.mem().samples[5]; long n0=m.pcm.size(); int b0=m.blocks;
   u.rcNew=5; u.opKind=4; run(u); CK(m.fcode==5); CK(m.blocks==(int)std::ceil(b0*15.0/48)); CK(std::labs((long)m.pcm.size()-(long)std::llround(n0*15.0/48))<=1); CK(u.rcNew==-1); }
 { Ui& u=*mk("RateConvert",5); u.opKind=4; u.opStart(4); int g=0; while(u.opSt&&g++<100) u.tick(50); CK(u.svSt==Ui::SvSt::CantExec); }
 { Ui& u=*mk("BitConvert",5); auto& m=u.mem().samples[5]; u.bcBit=4; u.opStart(5); int g=0; while(u.opSt&&g++<100) u.tick(50); bool ok=true; for(size_t i=0;i<(size_t)m.susE&&i<m.pcm.size();++i) if(m.pcm[i]%4096!=0 && m.pcm[i]!=32767) ok=false; CK(ok); }
 { Ui& u=*mk("CompExpand",5); u.ceThr=50; u.ceRatio=50; u.ceLevel=100; u.ceNorm=true; auto& m=u.mem().samples[5]; u.opStart(6); int g=0; while(u.opSt&&g++<100) u.tick(50); int pk=0; for(auto v:m.pcm) pk=std::max(pk,std::abs((int)v)); CK(pk>=32700); CK(u.svSt!=Ui::SvSt::CantExec); }
 { Ui& u=*mk("CompExpand",5); u.ceRatio=1000; u.ceLevel=1000; u.ceNorm=false; u.opStart(6); int g=0; while(u.opSt&&g++<100) u.tick(50); CK(u.svSt==Ui::SvSt::CantExec); }
 { Ui& u=*mk("Insert",6); u.inS2=0; auto& d=u.mem().samples[6]; long n0=d.pcm.size(); const auto& m2=u.mem().samples[0]; long l2=m2.susE; u.inF1=1000; u.opStart(7); int g=0; while(u.opSt&&g++<100) u.tick(50); printf("insert %ld -> %zu (+%ld)\n",n0,d.pcm.size(),l2); CK(d.pcm.size()>(size_t)n0); }
 { Ui& u=*mk("Mixing",6); u.inS2=0; u.inDelay=100; auto& d=u.mem().samples[6]; u.opStart(7); int g=0; while(u.opSt&&g++<100) u.tick(50); CK(d.words>0); }
 { Ui& u=*mk("Combine",6); u.inS2=0; auto& d=u.mem().samples[6]; u.inFd2=50; u.opStart(7); int g=0; while(u.opSt&&g++<100) u.tick(50); printf("combine words %ld\n",(long)d.words); CK(d.words>6624); }
 { Ui& u=*mk("Insert",6); u.inF1=150; int id,r,c0,n; long st; CK(u.inGroup(15*16+2,7*8+2,id,r,c0,n,st)&&id==1&&st==1); u.mouseDown(15*16+2,7*8+2,1); CK(u.inF1==151); u.mouseDown(14*16+2,7*8+2,1); CK(u.inF1==251); u.mouseDown(16*16+2,8*8+2,-1); CK(u.inT1==u.mem().samples[6].susE-1); }
 { Ui& u=*mk("Insert",6); u.mouseDown(12*16,10*8+2,1); CK(u.inS2>=0); }
 { Ui& u=*mk("Truncate",6); u.trFrom=1000; u.trTo=1000; u.mouseDown(10,24*8+2,-1); u.mouseDown(4*16+20,24*8+2,-1); }
 std::printf(fails?"FAILED %d\n":"ops ok\n",fails); return fails;
}
