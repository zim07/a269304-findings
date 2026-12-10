// lns.c B CMAX [REP=4e8] [CK1=1e10] [CK2=1e12]
// Least non-merging starts. For all starts n<=B: exit e(n)=first orbit value > B.
// Phase A: exit set E. Phase B: heap-walk all trunks from E up to CMAX with union-find, record the value at
// which each trunk joins the trunk of 1 ("height"). Phase C: descending DP propagates trunk profile to every n<=B.
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "fac.h"
#include "sieve.h"
#define INF UINT64_MAX
typedef unsigned long long ull;
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+1e-9*t.tv_nsec;}
static int cmpu64(const void*a,const void*b){u64 x=*(u64*)a,y=*(u64*)b;return x<y?-1:x>y;}
// --- exits
static u64 *ex; static u64 ne;
static u64 *hk; static uint32_t *hv; static u64 hmask;
static void hput(u64 k,uint32_t v){u64 h=(k*0x9E3779B97F4A7C15ULL)>>20&hmask; while(hk[h]){h=(h+1)&hmask;} hk[h]=k;hv[h]=v;}
static int64_t hget(u64 k){u64 h=(k*0x9E3779B97F4A7C15ULL)>>20&hmask; while(hk[h]){if(hk[h]==k)return hv[h];h=(h+1)&hmask;} return -1;}
// --- union find
static uint32_t *par,*nxt,*tail_,*sz; static char *has1; static u64 *height,*cur;
static uint32_t find(uint32_t x){while(par[x]!=x){par[x]=par[par[x]];x=par[x];}return x;}
typedef struct{u64 v; uint32_t a,b;} Ev; static Ev *ev; static u64 nev;
static uint32_t unite(uint32_t a,uint32_t b,u64 v){ // a,b roots
  ev[nev].v=v; ev[nev].a=a; ev[nev].b=b; nev++;
  if(has1[a]&&!has1[b]){ for(uint32_t x=b;x!=UINT32_MAX;x=nxt[x]) height[x]=v; }
  else if(has1[b]&&!has1[a]){ for(uint32_t x=a;x!=UINT32_MAX;x=nxt[x]) height[x]=v; }
  if(sz[a]<sz[b]){uint32_t t=a;a=b;b=t;}
  par[b]=a; sz[a]+=sz[b]; has1[a]|=has1[b]; nxt[tail_[a]]=b; tail_[a]=tail_[b]; return a; }
// --- heap
typedef struct{u64 v; uint32_t id;} He; static He *hp; static u64 hn;
static void hpush(u64 v,uint32_t id){u64 i=hn++; while(i){u64 p=(i-1)/2; if(hp[p].v<=v)break; hp[i]=hp[p]; i=p;} hp[i].v=v; hp[i].id=id;}
static He hpop(){He top=hp[0]; He last=hp[--hn]; u64 i=0; for(;;){u64 l=2*i+1; if(l>=hn)break; if(l+1<hn&&hp[l+1].v<hp[l].v)l++; if(hp[l].v>=last.v)break; hp[i]=hp[l]; i=l;} hp[i]=last; return top;}
#define NCK 2
int main(int argc,char**argv){
  u64 B=strtoull(argv[1],0,10); u64 CMAX=(u64)strtod(argv[2],0);
  u64 REP=argc>3?(u64)strtod(argv[3],0):400000000ULL; u64 CK[NCK]; CK[0]=argc>4?(u64)strtod(argv[4],0):10000000000ULL; CK[1]=argc>5?(u64)strtod(argv[5],0):1000000000000ULL; int MODE=argc>6?atoi(argv[6]):0;
  double t0=now(); sieve_init(B+10);
  u64 SEG=1<<18; u64 *g=malloc(8*SEG),*rem=malloc(8*SEG);
  // Phase A (parallel)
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
  u64 hs=1; while(hs<3*ne) hs<<=1; hmask=hs-1; hk=calloc(hs,8); hv=malloc(4*hs); for(u64 i=0;i<ne;i++) hput(ex[i],i);
  u64 e1=1; while(e1<=B) e1=step(e1); int64_t i1=hget(e1);
  printf("B=%llu CMAX=%llu: distinct exits above B: %llu ; exit of 1: %llu (idx %lld)  [%.1fs]\n",(ull)B,(ull)CMAX,(ull)ne,(ull)e1,(long long)i1,now()-t0); fflush(stdout);
  // Phase B
  par=malloc(4*ne);nxt=malloc(4*ne);tail_=malloc(4*ne);sz=malloc(4*ne);has1=calloc(ne,1);height=malloc(8*ne);cur=malloc(8*ne);
  ev=malloc(sizeof(Ev)*ne); nev=0; hp=malloc(sizeof(He)*ne); hn=0;
  for(u64 i=0;i<ne;i++){par[i]=i;nxt[i]=UINT32_MAX;tail_[i]=i;sz[i]=1;height[i]=INF;cur[i]=ex[i];hpush(ex[i],i);}
  has1[i1]=1; height[i1]=0;
  const double FAC=pow(10.0,0.125); double dec=pow(10.0,(floor(8*log10((double)B)+1e-9)+1)/8.0); // next decade mark for live-count printing
  uint32_t *ckroot[NCK]; u64 *ckval[NCK]; int ckdone[NCK]={0}; for(int c=0;c<NCK;c++){ckroot[c]=malloc(4*ne);ckval[c]=malloc(8*ne);}
  u64 nsteps=0; u64 live=ne;
  while(hn){ He t=hpop(); u64 v=t.v; uint32_t r=find(t.id);
    while((double)v>dec){ printf("  passed %.3g: live trunks %llu, steps so far %llu [%.1fs]\n",(double)dec,(ull)hn+1,(ull)nsteps,now()-t0);
      if(hn+1<=12){ cur[r]=v; printf("     [rep exit %llu cur %llu has1 %d] ",(ull)ex[r],(ull)v,has1[r]); for(u64 q=0;q<hn;q++){uint32_t rr=find(hp[q].id); printf("[rep exit %llu cur %llu has1 %d] ",(ull)ex[rr],(ull)hp[q].v,has1[rr]);} printf("\n"); }
      fflush(stdout); dec*=FAC; }
    for(int c=0;c<NCK;c++) if(!ckdone[c]&&v>CK[c]){ ckdone[c]=1; cur[r]=v; for(u64 i=0;i<ne;i++){ckroot[c][i]=find(i);} for(u64 i=0;i<ne;i++) ckval[c][i]=cur[find(i)]; }
    if(v>CMAX) break;
    while(hn&&hp[0].v==v){ He t2=hpop(); uint32_t r2=find(t2.id); if(r2!=r){ r=unite(r,r2,v); live--; } }
    u64 s=step(v); nsteps++; cur[r]=s; hpush(s,r); }
  if(CMAX==0) return 0;
  printf("Phase B done: steps %llu, merge events %llu, live at end %llu [%.1fs]\n",(ull)nsteps,(ull)nev,(ull)hn+1,now()-t0); fflush(stdout);
  int C0=0; { u64 p=1; while(p<=B+B/2+1){p*=10;C0++;} }
  // profiles: key = (hdec, ckroot0 or -1, ckroot1 or -1)
  typedef struct{int hd; int64_t r0,r1; uint32_t idx;} Key; Key *ky=malloc(sizeof(Key)*ne);
  for(u64 i=0;i<ne;i++){ int hd; if(height[i]==INF) hd=99; else { hd=0; u64 p=1; while(p<height[i]){p*=10;hd++;} if(hd<C0)hd=C0; }
    ky[i].hd=hd; ky[i].r0=(height[i]>CK[0])?(int64_t)ckroot[0][i]:-1; ky[i].r1=(height[i]>CK[1])?(int64_t)ckroot[1][i]:-1; ky[i].idx=i; }
  int cmpk(const void*a,const void*b){const Key*x=a,*y=b; if(x->hd!=y->hd)return x->hd<y->hd?-1:1; if(x->r0!=y->r0)return x->r0<y->r0?-1:1; if(x->r1!=y->r1)return x->r1<y->r1?-1:1; return 0;}
  qsort(ky,ne,sizeof(Key),cmpk); uint16_t *prof=malloc(2*ne); int np=0;
  Key *pk=malloc(sizeof(Key)*65536);
  for(u64 i=0;i<ne;i++){ if(i==0||cmpk(&ky[i],&ky[i-1])!=0){ if(np==65535){printf("too many profiles\n");return 1;} pk[np]=ky[i]; np++; } prof[ky[i].idx]=np-1; }
  printf("profiles: %d\n",np); fflush(stdout);
  if(MODE==1){ printf("(Phase C skipped)\n"); return 0; }
  // Phase C
  u64 W=B/3+SEG+16; uint16_t *win=malloc(2*W); u64 *cntR=calloc(np,8),*cntB=calloc(np,8),*mins=calloc(np,8);
  for(u64 R=B+1;R>1;){ u64 L=R>SEG+1?R-SEG:1; gpf_segment(L,R,g,rem);
    for(u64 n=R-1;n>=L;n--){ u64 s=n+n/g[n-L]+1; uint16_t lab; if(s>B){ int64_t j=hget(s); if(j<0){printf("missing exit %llu\n",(ull)s);return 1;} lab=prof[j]; } else lab=win[s%W];
      win[n%W]=lab; cntB[lab]++; if(n<=REP)cntR[lab]++; mins[lab]=n; if(n==L)break; }
    R=L; }
  printf("Phase C done [%.1fs]\n",now()-t0);
  // Report 1: by decade
  printf("\n== least start (<=B) not meeting orbit of 1 at or below C ==\n");
  for(int c=C0;c<=18;c++){ u64 C=1; for(int j=0;j<c;j++)C*=10; if(C>CMAX)break; u64 mn=INF,cr=0,cb=0;
    for(int p=0;p<np;p++) if(pk[p].hd>c){ if(mins[p]<mn)mn=mins[p]; cr+=cntR[p]; cb+=cntB[p]; }
    printf("C=1e%d: least failing start %llu ; #failing <=%.0e: %llu ; #failing <=B: %llu\n",c,mn==INF?0ULL:(ull)mn,(double)REP,(ull)cr,(ull)cb); }
  // Report 2: groups at checkpoints
  for(int c=0;c<NCK;c++){ if(!ckdone[c]) continue; printf("\n== failing starts grouped by trunk at C=%.0e ==\n",(double)CK[c]);
    // aggregate per root
    typedef struct{int64_t root; u64 cr,cb,mn,val,h;} G; G *gs=malloc(sizeof(G)*np); int ng=0;
    for(int p=0;p<np;p++){ int64_t r=c==0?pk[p].r0:pk[p].r1; if(r<0)continue; if(cntB[p]==0)continue; int f=-1; for(int q=0;q<ng;q++) if(gs[q].root==r){f=q;break;}
      if(f<0){f=ng++; gs[f].root=r; gs[f].cr=gs[f].cb=0; gs[f].mn=INF; gs[f].val=ckval[c][r]; gs[f].h=height[r];}
      gs[f].cr+=cntR[p]; gs[f].cb+=cntB[p]; if(mins[p]<gs[f].mn)gs[f].mn=mins[p]; }
    for(int a=0;a<ng;a++)for(int b=a+1;b<ng;b++) if(gs[b].mn<gs[a].mn){G t=gs[a];gs[a]=gs[b];gs[b]=t;}
    printf("%d failing trunks (containing some start <=B)\n",ng);
    for(int a=0;a<ng&&a<60;a++){ printf("  least start %11llu  #<=REP %10llu  #<=B %10llu  exit above C %llu  joins 1 at ",(ull)gs[a].mn,(ull)gs[a].cr,(ull)gs[a].cb,(ull)gs[a].val);
      if(gs[a].h==INF) printf(">%.0e\n",(double)CMAX); else printf("%llu\n",(ull)gs[a].h); }
    // merge events among these groups after CK
    printf("  merges after C among trunks (labelled by least start), first 80:\n");
    // fresh UF over exits: replay events with v > CK
    uint32_t *p2=malloc(4*ne); for(u64 i=0;i<ne;i++) p2[i]=ckroot[c][i];
    u64 *lmin=malloc(8*ne); for(u64 i=0;i<ne;i++) lmin[i]=INF; for(int a=0;a<ng;a++) lmin[gs[a].root]=gs[a].mn; lmin[ckroot[c][i1]]=1;
    int printed=0;
    for(u64 e=0;e<nev;e++){ if(ev[e].v<=CK[c])continue; uint32_t a=ev[e].a,b=ev[e].b; while(p2[a]!=a)a=p2[a]; while(p2[b]!=b)b=p2[b]; if(a==b)continue;
      if(lmin[a]!=INF&&lmin[b]!=INF&&printed<80){ printf("    at %llu: [%llu] + [%llu]\n",(ull)ev[e].v,(ull)lmin[a],(ull)lmin[b]); printed++; }
      p2[b]=a; if(lmin[b]<lmin[a])lmin[a]=lmin[b]; }
  }
  printf("total time %.1fs\n",now()-t0); return 0; }
