// pairs.c X NPAIRS LIM SEED : random pairs a,b uniform in [X,2X]; merge-walk until common term or both > LIM.
// Output per pair: a b meetvalue(0=none<=LIM) clock_a clock_b ; plus the value at which each decade 10^k*X is passed? (kept minimal)
#include <stdio.h>
#include <stdlib.h>
#include "fac.h"
typedef unsigned long long ull;
static u64 sm(u64 *s){u64 z=(*s+=0x9E3779B97F4A7C15ULL); z=(z^(z>>30))*0xBF58476D1CE4E5B9ULL; z=(z^(z>>27))*0x94D049BB133111EBULL; return z^(z>>31);}
int main(int argc,char**argv){ u64 X=(u64)strtod(argv[1],0); int N=atoi(argv[2]); u64 LIM=(u64)strtod(argv[3],0); u64 seed=strtoull(argv[4],0,10);
  #pragma omp parallel for schedule(dynamic,1)
  for(int i=0;i<N;i++){ u64 s=seed*1000003ULL+i; u64 a=X+sm(&s)%(X+1), b=X+sm(&s)%(X+1); u64 a0=a,b0=b; u64 ia=0,ib=0; u64 meet=0;
    while(1){ if(a==b){meet=a;break;} if(a<b){ if(a>LIM)break; a=step(a);ia++;} else { if(b>LIM)break; b=step(b);ib++;} if(a>LIM&&b>LIM)break; }
    #pragma omp critical
    { printf("%llu %llu %llu %llu %llu\n",(ull)a0,(ull)b0,(ull)meet,(ull)ia,(ull)ib); fflush(stdout); } }
  return 0; }
