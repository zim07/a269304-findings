// orbclass.c a L : walk orbit of a up to L; per decade print term count N and counts per class mod 60.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../compute/fac.h"
int main(int argc,char**argv){ u64 x=strtoull(argv[1],0,10); u64 L=(u64)strtod(argv[2],0);
  u64 dec=1; while(dec*10<=x) dec*=10; long cnt[60]; memset(cnt,0,sizeof cnt); long N=0; int k=0; for(u64 t=dec;t>1;t/=10)k++;
  while(x<=L){ if(x>=dec*10){ printf("k %d N %ld |",k,N); for(int c=1;c<60;c+=2) printf(" %ld",cnt[c]); printf("\n"); fflush(stdout); memset(cnt,0,sizeof cnt); N=0; dec*=10; k++; }
    N++; cnt[x%60]++; x=x+x/gpf(x)+1; }
  printf("k %d N %ld | (partial)\n",k,N); }
