// orbbins.c a L : walk orbit of a up to L; per bin [10^(j/4), 10^((j+1)/4)) print j and counts per odd class mod 60.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../compute/fac.h"
int main(int argc,char**argv){ u64 x=strtoull(argv[1],0,10); u64 L=(u64)strtod(argv[2],0);
  int j=(int)floor(4*log10((double)x)); double hi=pow(10,(j+1)/4.0); long cnt[60]; memset(cnt,0,sizeof cnt);
  while(x<=L){ if((double)x>=hi){ printf("j %d |",j); for(int c=1;c<60;c+=2) printf(" %ld",cnt[c]); printf("\n"); fflush(stdout); memset(cnt,0,sizeof cnt); j++; hi=pow(10,(j+1)/4.0); continue; }
    cnt[x%60]++; x=x+x/gpf(x)+1; }
}
