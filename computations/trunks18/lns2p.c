// lns2p.c B CMAX EXITFILE [load] : patched copy of scratch/compute/lns2.c (Phases A and B only, same algorithm),
// to recover the identities of the trunks that survive to CMAX.
// Changes vs lns2.c: no hash table (binary search in the sorted exit array), no merge-event log, no checkpoint
// roots, no profiles, no Phase C (all unused for MODE=1). Added: per trunk the least exit (= least exit index,
// exits are sorted) and the number of exits; at the integer checkpoints 1e13..1e18 (and at every 10^(1/8) mark
// while <= 40 trunks are live) the list of live trunks: least exit, current head value (first trunk value above
// the mark), #exits, whether it contains the orbit of 1. The exit set is written to EXITFILE (u64 binary), or
// read from it with the 4th argument "load" (skips Phase A).
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "fac.h"
#include "sieve.h"
typedef unsigned long long ull;
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+1e-9*t.tv_nsec;}
static int cmpu64(const void*a,const void*b){u64 x=*(u64*)a,y=*(u64*)b;return x<y?-1:x>y;}
static u64 *ex; static u64 ne;
static int64_t idx_of(u64 v){ u64 lo=0,hi=ne; while(lo<hi){u64 m=(lo+hi)/2; if(ex[m]<v)lo=m+1; else hi=m;} return (lo<ne&&ex[lo]==v)?(int64_t)lo:-1; }
static uint32_t *par,*nxt,*tail_,*sz,*mnx; static char *has1; static u64 *cur;
static uint32_t find(uint32_t x){while(par[x]!=x){par[x]=par[par[x]];x=par[x];}return x;}
static uint32_t unite(uint32_t a,uint32_t b){
  if(sz[a]<sz[b]){uint32_t t=a;a=b;b=t;}
  par[b]=a; sz[a]+=sz[b]; has1[a]|=has1[b]; if(mnx[b]<mnx[a]) mnx[a]=mnx[b]; nxt[tail_[a]]=b; tail_[a]=tail_[b]; return a; }
typedef struct{u64 v; uint32_t id;} He; static He *hp; static u64 hn;
static void hpush(u64 v,uint32_t id){u64 i=hn++; while(i){u64 p=(i-1)/2; if(hp[p].v<=v)break; hp[i]=hp[p]; i=p;} hp[i].v=v; hp[i].id=id;}
static He hpop(){He top=hp[0]; He last=hp[--hn]; u64 i=0; for(;;){u64 l=2*i+1; if(l>=hn)break; if(l+1<hn&&hp[l+1].v<hp[l].v)l++; if(hp[l].v>=last.v)break; hp[i]=hp[l]; i=l;} hp[i]=last; return top;}
static void dump(const char*tag,u64 v,uint32_t r){ // live trunks: popped (v,r) + heap
  printf("TRUNKS %s live %llu\n",tag,(ull)hn+1);
  printf("  T minexit %llu head %llu nexits %u has1 %d\n",(ull)ex[mnx[r]],(ull)v,sz[r],has1[r]);
  for(u64 q=0;q<hn;q++){uint32_t rr=find(hp[q].id); printf("  T minexit %llu head %llu nexits %u has1 %d\n",(ull)ex[mnx[rr]],(ull)hp[q].v,sz[rr],has1[rr]);}
  fflush(stdout); }
int main(int argc,char**argv){
  u64 B=strtoull(argv[1],0,10); u64 CMAX=(u64)strtod(argv[2],0); const char*EF=argv[3]; int LOAD=argc>4&&!strcmp(argv[4],"load");
  double t0=now();
  if(LOAD){ FILE*f=fopen(EF,"rb"); fseek(f,0,SEEK_END); ne=ftell(f)/8; fseek(f,0,SEEK_SET); ex=malloc(8*ne); if(fread(ex,8,ne,f)!=ne){printf("read error\n");return 1;} fclose(f); }
  else {
  sieve_init(B+10);
  u64 SEG=1<<18;
  // Phase A (parallel), identical to lns2.c
  u64 L0=(2*(B>3?B-1:1))/3; if(L0<1)L0=1; ne=0; u64 nseg=(B+1-L0+SEG-1)/SEG; u64 cap=1<<20; ex=malloc(8*cap);
  #pragma omp parallel
  { u64 *gg=malloc(8*SEG),*rr=malloc(8*SEG); u64 lc=1<<16, ln=0; u64 *lx=malloc(8*lc);
    #pragma omp for schedule(dynamic,16)
    for(u64 si=0;si<nseg;si++){ u64 L=L0+si*SEG; u64 R=L+SEG; if(R>B+1)R=B+1; gpf_segment(L,R,gg,rr);
      for(u64 n=L;n<R;n++){ u64 s=n+n/gg[n-L]+1; if(s>B){ if(ln==lc){ qsort(lx,ln,8,cmpu64); u64 k2=0; for(u64 i=0;i<ln;i++) if(k2==0||lx[i]!=lx[k2-1]) lx[k2++]=lx[i]; ln=k2; if(ln>lc/2){lc*=2; lx=realloc(lx,8*lc);} } lx[ln++]=s; } } }
    #pragma omp critical
    { if(ne+ln>cap){ while(ne+ln>cap) cap*=2; ex=realloc(ex,8*cap);} memcpy(ex+ne,lx,8*ln); ne+=ln; }
    free(gg); free(rr); free(lx); }
  qsort(ex,ne,8,cmpu64); u64 k=0; for(u64 i=0;i<ne;i++) if(k==0||ex[i]!=ex[k-1]) ex[k++]=ex[i]; ne=k;
  FILE*f=fopen(EF,"wb"); fwrite(ex,8,ne,f); fclose(f);
  }
  u64 e1=1; while(e1<=B) e1=step(e1); int64_t i1=idx_of(e1);
  printf("B=%llu CMAX=%llu: distinct exits above B: %llu ; exit of 1: %llu (idx %lld)  [%.1fs]\n",(ull)B,(ull)CMAX,(ull)ne,(ull)e1,(long long)i1,now()-t0); fflush(stdout);
  // Phase B, same walk as lns2.c
  par=malloc(4*ne);nxt=malloc(4*ne);tail_=malloc(4*ne);sz=malloc(4*ne);mnx=malloc(4*ne);has1=calloc(ne,1);cur=malloc(8*ne);
  hp=malloc(sizeof(He)*ne); hn=0;
  for(u64 i=0;i<ne;i++){par[i]=i;nxt[i]=UINT32_MAX;tail_[i]=i;sz[i]=1;mnx[i]=i;cur[i]=ex[i];hpush(ex[i],i);}
  has1[i1]=1;
  const double FAC=pow(10.0,0.125); double dec=pow(10.0,(floor(8*log10((double)B)+1e-9)+1)/8.0);
  u64 ick=10000000000000ULL; // next integer checkpoint 1e13, 1e14, ...
  u64 nsteps=0;
  while(hn){ He t=hpop(); u64 v=t.v; uint32_t r=find(t.id);
    while((double)v>dec){ printf("  passed %.3g: live trunks %llu, steps so far %llu [%.1fs]\n",(double)dec,(ull)hn+1,(ull)nsteps,now()-t0);
      if(hn+1<=40){ char tg[64]; snprintf(tg,64,"mark %.3g",dec); dump(tg,v,r); }
      fflush(stdout); dec*=FAC; }
    while(ick && v>ick){ char tg[64]; snprintf(tg,64,"checkpoint %llu",(ull)ick); if(hn+1<=1000) dump(tg,v,r); else printf("TRUNKS %s live %llu (not listed)\n",tg,(ull)hn+1); ick=(ick<=CMAX/10)?ick*10:0; }
    if(v>CMAX) break;
    while(hn&&hp[0].v==v){ He t2=hpop(); uint32_t r2=find(t2.id); if(r2!=r){ r=unite(r,r2); } }
    u64 s=step(v); nsteps++; cur[r]=s; hpush(s,r); }
  printf("Phase B done: steps %llu, live at end %llu [%.1fs]\n",(ull)nsteps,(ull)hn+1,now()-t0);
  printf("total time %.1fs\n",now()-t0); return 0; }
