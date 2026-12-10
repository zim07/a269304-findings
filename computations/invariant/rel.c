// rel.c a b lo hi D : merge-walk orbits of a,b; whenever both heads in [lo,hi] and |b-a|<=D, count (b-a) mod m,
// and head residues mod m (for the independence expectation). Prints per modulus: m, n, counts dm[], fa[], fb[].
#include <stdio.h>
#include <stdlib.h>
#include "../compute/fac.h"
static const int M[8]={4,8,3,9,5,7,11,13};
int main(int argc,char**argv){ u64 a=strtoull(argv[1],0,10), b=strtoull(argv[2],0,10); double lo=strtod(argv[3],0), hi=strtod(argv[4],0); long long D=atoll(argv[5]);
  long dm[8][13]={{0}}, fa[8][13]={{0}}, fb[8][13]={{0}}, n=0;
  while((double)(a<b?a:b)<=hi){ if(a<b) a=step(a); else b=step(b);
    if(a==b){ printf("MEET %llu\n",(unsigned long long)a); return 1; }
    if((double)a>=lo && (double)b>=lo && (double)a<=hi && (double)b<=hi){ long long d=(long long)b-(long long)a;
      if(d<=D && d>=-D){ n++; for(int i=0;i<8;i++){ int m=M[i]; dm[i][((d%m)+m)%m]++; fa[i][a%m]++; fb[i][b%m]++; } } } }
  for(int i=0;i<8;i++){ printf("%d %ld |",M[i],n); for(int r=0;r<M[i];r++) printf(" %ld %ld %ld",dm[i][r],fa[i][r],fb[i][r]); printf("\n"); } return 0; }
