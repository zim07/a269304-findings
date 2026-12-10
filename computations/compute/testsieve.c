#include <stdio.h>
#include "fac.h"
#include "sieve.h"
int main(int argc,char**argv){ u64 L=strtoull(argv[1],0,10), R=strtoull(argv[2],0,10); sieve_init(R);
  u64 *g=malloc(8*(R-L)),*rem=malloc(8*(R-L)); gpf_segment(L,R,g,rem); u64 bad=0;
  for(u64 n=L;n<R;n++){ if(g[n-L]!=gpf(n)){ if(bad<5) printf("mismatch %llu %llu %llu\n",(unsigned long long)n,(unsigned long long)g[n-L],(unsigned long long)gpf(n)); bad++;} }
  printf("checked %llu bad %llu\n",(unsigned long long)(R-L),(unsigned long long)bad); }
