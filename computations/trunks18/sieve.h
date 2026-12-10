// sieve.h: segmented greatest-prime-factor sieve. gpf_segment(L,R,g) fills g[i]=gpf(L+i) for L+i in [L,R), L>=1.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
static uint32_t *SP; static u64 *SPINV; static int NSP;
static void sieve_init(u64 maxn){ u64 s=(u64)sqrtl((long double)maxn)+2; char *c=calloc(s+1,1); NSP=0;
  SP=malloc(sizeof(uint32_t)*(s/2+10)); SPINV=malloc(sizeof(u64)*(s/2+10));
  for(u64 i=2;i<=s;i++) if(!c[i]){ SP[NSP]=i; u64 x=i; for(int k=0;k<6;k++) x*=2-i*x; SPINV[NSP]=x; NSP++; for(u64 j=i*i;j<=s;j+=i) c[j]=1; }
  free(c); }
static void gpf_segment(u64 L,u64 R,u64 *g,u64 *rem){ u64 n=R-L;
  for(u64 i=0;i<n;i++){ rem[i]=L+i; g[i]=1; }
  // p=2
  for(u64 j=(L+1)&~1ULL; j<R; j+=2){ u64 i=j-L; rem[i]>>=__builtin_ctzll(rem[i]); g[i]=2; }
  for(int k=1;k<NSP;k++){ u64 p=SP[k]; if(p*p>=R) { if(p*p>R-1) break; } u64 inv=SPINV[k];
    u64 j=((L+p-1)/p)*p; for(;j<R;j+=p){ u64 i=j-L; rem[i]*=inv; g[i]=p; }
    for(u64 pk=p*p; pk<R; ){ u64 j2=((L+pk-1)/pk)*pk; for(;j2<R;j2+=pk) rem[j2-L]*=inv; if(pk> (R-1)/p) break; pk*=p; } }
  for(u64 i=0;i<n;i++) if(rem[i]>1) g[i]=rem[i];
}
