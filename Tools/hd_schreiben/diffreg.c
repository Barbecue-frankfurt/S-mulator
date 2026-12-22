#include <stdio.h>
#include <stdlib.h>
int main(int c, char**v){ FILE*a=fopen(v[1],"rb"),*b=fopen(v[2],"rb"); static unsigned char A[1<<20],B[1<<20]; long off=0; long rs=-1, re=-1, n=0, nreg=0;
 for(;;){ size_t x=fread(A,1,sizeof A,a), y=fread(B,1,sizeof B,b); if(!x||!y)break;
  for(size_t i=0;i<x&&i<y;i++){ if(A[i]!=B[i]){ long p=off+i; n++; if(rs>=0 && p-re<=256){re=p;} else { if(rs>=0){printf("%08lx-%08lx (%ld)\n",rs,re,re-rs+1);nreg++;} rs=re=p; } } }
  off+=x; }
 if(rs>=0){printf("%08lx-%08lx (%ld)\n",rs,re,re-rs+1);nreg++;} fprintf(stderr,"bytes %ld regions %ld\n",n,nreg); }
