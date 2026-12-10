// hz3.c N SEED LO HI CMAX : N random starts in [LO,HI] (splitmix64, fixed seed), merge-walk all orbits together
// (min-heap + union-find). Prints live trunk count at every quarter-decade mark and every merge height.
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include "../compute/fac.h"
typedef unsigned long long ull;
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+1e-9*t.tv_nsec;}
static u64 sm; static u64 rnd(){u64 z=(sm+=0x9E3779B97F4A7C15ULL); z=(z^(z>>30))*0xBF58476D1CE4E5B9ULL; z=(z^(z>>27))*0x94D049BB133111EBULL; return z^(z>>31);}
static uint32_t *par; static uint32_t find(uint32_t x){while(par[x]!=x){par[x]=par[par[x]];x=par[x];}return x;}
typedef struct{u64 v; uint32_t id;} He; static He *hp; static u64 hn;
static void hpush(u64 v,uint32_t id){u64 i=hn++; while(i){u64 p=(i-1)/2; if(hp[p].v<=v)break; hp[i]=hp[p]; i=p;} hp[i].v=v; hp[i].id=id;}
static He hpop(){He top=hp[0]; He last=hp[--hn]; u64 i=0; for(;;){u64 l=2*i+1; if(l>=hn)break; if(l+1<hn&&hp[l+1].v<hp[l].v)l++; if(hp[l].v>=last.v)break; hp[i]=hp[l]; i=l;} hp[i]=last; return top;}
int main(int argc,char**argv){
  int N=atoi(argv[1]); sm=strtoull(argv[2],0,10); u64 LO=(u64)strtod(argv[3],0), HI=(u64)strtod(argv[4],0); u64 CMAX=(u64)strtod(argv[5],0);
  double t0=now(); par=malloc(4*N); hp=malloc(sizeof(He)*N); u64 *st=malloc(8*N);
  for(int i=0;i<N;i++){ st[i]=LO+rnd()%(HI-LO+1); par[i]=i; hpush(st[i],i); }
  int j=(int)floor(4*log10((double)LO)+1e-9)+1; double mark=pow(10.0,j/4.0);
  u64 live=N, nsteps=0;
  printf("# N=%d seed=%s range [%llu,%llu] CMAX=%llu\n",N,argv[2],(ull)LO,(ull)HI,(ull)CMAX);
  while(hn){ He t=hpop(); u64 v=t.v; uint32_t r=find(t.id);
    while((double)v>mark && mark<=(double)CMAX*1.0000001){ printf("MARK j=%d h=%.4g live=%llu steps=%llu t=%.1fs\n",j,mark,(ull)live,(ull)nsteps,now()-t0); fflush(stdout); j++; mark=pow(10.0,j/4.0); }
    if(v>CMAX) break;
    while(hn&&hp[0].v==v){ He t2=hpop(); uint32_t r2=find(t2.id); if(r2!=r){ par[r2]=r; live--; printf("MERGE v=%llu log10=%.4f live_after=%llu\n",(ull)v,log10((double)v),(ull)live);} }
    hpush(step(v),r); nsteps++; }
  printf("# done steps=%llu live=%llu t=%.1fs\n",(ull)nsteps,(ull)live,now()-t0); return 0; }
