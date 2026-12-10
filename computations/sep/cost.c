// cost.c a X B : walk orbit of a until > X; simulate cost of Lean gpfC (strip with B!, else trial division).
#include <stdio.h>
#include <stdlib.h>
#include "../compute/fac.h"
static u64 nxt(u64 d){ if(d<5) return d==2?3:5; return d%6==5?d+2:d+4; }
int main(int argc,char**argv){ u64 a=strtoull(argv[1],0,10); double X=strtod(argv[2],0); u64 B=strtoull(argv[3],0,10);
  u64 steps=0, smooth=0, trialIt=0, maxIt=0, bigsq=0;
  u64 x=a;
  while((double)x<=X){
    // factor x: is it B-smooth?  gpf(x) <= B ?
    u64 p=gpf(x);
    if(x >= (B+1)*(B+1)) bigsq++;
    if(p<=B || x>=(B+1)*(B+1)){ smooth++;
      u64 m=x,d=2,it=0; for(;;){ it++; if(m<d*d) break; if(m%d==0) m/=d; else d=nxt(d);} trialIt+=it; if(it>maxIt)maxIt=it; }
    x=x+x/p+1; steps++; }
  printf("a=%llu X=%.3g B=%llu: steps %llu, smooth %llu (%.1f%%), trial iters %llu (avg %.0f per smooth, max %llu), over-B^2 %llu, exit %llu\n",
    (unsigned long long)a,X,(unsigned long long)B,(unsigned long long)steps,(unsigned long long)smooth,100.0*smooth/steps,
    (unsigned long long)trialIt,(double)trialIt/(smooth?smooth:1),(unsigned long long)maxIt,(unsigned long long)bigsq,(unsigned long long)x);
}
