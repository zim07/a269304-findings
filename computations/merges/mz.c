// mz.c N SEED LO HI CMAX : copy of scratch/hazard3/hz3.c (N random starts in [LO,HI], splitmix64 with fixed seed,
// all orbits merge-walked together with a min-heap + union-find), extended to log every merge with both preimages.
// Output lines:
//   MARK j h live steps t                       (live family count at every quarter-decade mark, as in hz3)
//   M v x1 x2 s1 s2 n1 n2 k1 k2 b1 b2 live      (one per merge of two distinct families at vertex v)
//     x_i = previous term of side i's walker (the preimage of v on that side; 0 if v is a start of side i, i.e. absorption)
//     s_i = least start of family i, n_i = number of starts in family i, k_i = clock (steps from s_i to v),
//     b_i = height of the last merge that family i took part in (= s_i if none), live = families after the merge.
//     Side 1 is the side with the larger preimage x (then P(x1) > P(x2) is automatic).
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include "fac.h"
typedef unsigned long long ull;
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+1e-9*t.tv_nsec;}
static u64 sm; static u64 rnd(){u64 z=(sm+=0x9E3779B97F4A7C15ULL); z=(z^(z>>30))*0xBF58476D1CE4E5B9ULL; z=(z^(z>>27))*0x94D049BB133111EBULL; return z^(z>>31);}
static uint32_t *par; static uint32_t find(uint32_t x){while(par[x]!=x){par[x]=par[par[x]];x=par[x];}return x;}
typedef struct{u64 v, prev, clk; uint32_t id;} He; static He *hp; static u64 hn;
static void hpush(He e){u64 i=hn++; while(i){u64 p=(i-1)/2; if(hp[p].v<=e.v)break; hp[i]=hp[p]; i=p;} hp[i]=e;}
static He hpop(){He top=hp[0]; He last=hp[--hn]; u64 i=0; for(;;){u64 l=2*i+1; if(l>=hn)break; if(l+1<hn&&hp[l+1].v<hp[l].v)l++; if(hp[l].v>=last.v)break; hp[i]=hp[l]; i=l;} hp[i]=last; return top;}
static u64 *least, *birth; static uint32_t *size;   // per root
int main(int argc,char**argv){
  if(argc<6){fprintf(stderr,"usage: mz N SEED LO HI CMAX\n");return 1;}
  int N=atoi(argv[1]); sm=strtoull(argv[2],0,10); u64 LO=(u64)strtod(argv[3],0), HI=(u64)strtod(argv[4],0); u64 CMAX=(u64)strtod(argv[5],0);
  double t0=now(); par=malloc(4*N); hp=malloc(sizeof(He)*N); least=malloc(8*N); birth=malloc(8*N); size=malloc(4*N);
  for(int i=0;i<N;i++){ u64 s=LO+rnd()%(HI-LO+1); par[i]=i; least[i]=s; birth[i]=s; size[i]=1; He e={s,0,0,(uint32_t)i}; hpush(e); }
  int j=(int)floor(4*log10((double)LO)+1e-9)+1; double mark=pow(10.0,j/4.0);
  u64 live=N, nsteps=0;
  printf("# mz N=%d seed=%s range [%llu,%llu] CMAX=%llu\n",N,argv[2],(ull)LO,(ull)HI,(ull)CMAX);
  while(hn){ He t=hpop(); u64 v=t.v; uint32_t r=find(t.id);
    while((double)v>mark && mark<=(double)CMAX*1.0000001){ printf("MARK %d %.4g %llu %llu %.1f\n",j,mark,(ull)live,(ull)nsteps,now()-t0); fflush(stdout); j++; mark=pow(10.0,j/4.0); }
    if(v>CMAX) break;
    while(hn&&hp[0].v==v){ He t2=hpop(); uint32_t r2=find(t2.id);
      if(r2!=r){
        He a=t, b=t2; uint32_t ra=r, rb=r2; if(b.prev>a.prev){He tt=a;a=b;b=tt; uint32_t q=ra;ra=rb;rb=q;}
        live--;
        printf("M %llu %llu %llu %llu %llu %u %u %llu %llu %llu %llu %llu\n",(ull)v,(ull)a.prev,(ull)b.prev,(ull)least[ra],(ull)least[rb],
               size[ra],size[rb],(ull)a.clk,(ull)b.clk,(ull)birth[ra],(ull)birth[rb],(ull)live);
        // merged family: root r keeps the head; it continues with the clock of the side with the smaller least start
        u64 nl = least[r]<least[r2]?least[r]:least[r2]; u64 nclk = least[r]<=least[r2]? t.clk : t2.clk;
        par[r2]=r; least[r]=nl; size[r]+=size[r2]; birth[r]=v; t.clk=nclk;
      }
    }
    He e={step(v),v,t.clk+1,r}; hpush(e); nsteps++; }
  printf("# done steps=%llu live=%llu t=%.1fs\n",(ull)nsteps,(ull)live,now()-t0); return 0; }
