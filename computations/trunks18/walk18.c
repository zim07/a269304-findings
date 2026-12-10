// walk18.c LIMIT START_1 ... START_k : walk the k orbits together in increasing order (merge-walk, as in
// scratch/pair.c) and report any value <= LIMIT shared by two orbits. Each orbit is produced by a separate
// `./orbit START LIMIT` process (so the factoring runs in parallel); this process only merges.
// Correctness: all orbits are strictly increasing; the orbit with the smallest current value is advanced, so a
// common value v is the current value of both orbits at the moment v becomes the minimum, and is detected.
// Also prints, per orbit, the number of steps and the first term above 1e13, 1e14, ..., 1e18.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
typedef uint64_t u64; typedef unsigned long long ull;
#define MAXK 64
#define NB 8192
static FILE *fp[MAXK]; static u64 buf[MAXK][NB]; static int bn[MAXK], bi[MAXK];
static int next(int i, u64 *v){ if(bi[i]==bn[i]){ bn[i]=fread(buf[i],8,NB,fp[i]); bi[i]=0; if(bn[i]<=0) return 0; } *v=buf[i][bi[i]++]; return 1; }
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+1e-9*t.tv_nsec;}
int main(int argc,char**argv){ u64 L=strtoull(argv[1],0,10); int k=argc-2; if(k>MAXK) return 1;
  u64 st[MAXK], cur[MAXK], nst[MAXK]; u64 ck[MAXK][6]; double t0=now();
  for(int i=0;i<k;i++){ st[i]=strtoull(argv[i+2],0,10); char cmd[256]; snprintf(cmd,256,"./orbit %llu %llu",(ull)st[i],(ull)L);
    fp[i]=popen(cmd,"r"); if(!fp[i]||!next(i,&cur[i])||cur[i]!=st[i]){ printf("producer %d failed\n",i); return 1; } nst[i]=0; for(int c=0;c<6;c++) ck[i][c]=0; }
  u64 pw[6]; pw[0]=10000000000000ULL; for(int c=1;c<6;c++) pw[c]=pw[c-1]*10;
  u64 coll=0, steps=0; u64 rep=10000000000000ULL;
  for(;;){ int m=-1; for(int i=0;i<k;i++) if(cur[i]<=L && (m<0||cur[i]<cur[m])) m=i;
    if(m<0) break; // all orbits above L
    for(int i=0;i<k;i++) if(i!=m && cur[i]==cur[m]){ printf("COLLISION: orbits %d (start %llu) and %d (start %llu) share %llu\n",m,(ull)st[m],i,(ull)st[i],(ull)cur[m]); coll++; }
    if(coll>=20) break;
    u64 v; if(!next(m,&v)){ printf("producer %d ended early at %llu\n",m,(ull)cur[m]); return 1; }
    if(v<=cur[m]){ printf("orbit %d not increasing at %llu\n",m,(ull)cur[m]); return 1; }
    for(int c=0;c<6;c++) if(cur[m]<=pw[c] && v>pw[c]) ck[m][c]=v;
    cur[m]=v; nst[m]++; steps++;
    if(cur[m]>rep){ int all=1; for(int i=0;i<k;i++) if(cur[i]<=rep) all=0; if(all){ printf("  all %d orbits passed %.0e: steps %llu [%.0fs]\n",k,(double)rep,(ull)steps,now()-t0); fflush(stdout); rep*=10; } } }
  printf("\nLIMIT %llu, %d orbits, total steps %llu, collisions %llu [%.0fs]\n",(ull)L,k,(ull)steps,(ull)coll,now()-t0);
  for(int i=0;i<k;i++){ printf("orbit %2d start %llu steps %llu first>1e13 %llu >1e14 %llu >1e15 %llu >1e16 %llu >1e17 %llu >1e18 %llu\n",i,(ull)st[i],(ull)nst[i],
    (ull)ck[i][0],(ull)ck[i][1],(ull)ck[i][2],(ull)ck[i][3],(ull)ck[i][4],(ull)ck[i][5]); }
  if(coll==0) printf("RESULT: no two of the %d orbits share a term <= %llu (%d pairs)\n",k,(ull)L,k*(k-1)/2);
  for(int i=0;i<k;i++) pclose(fp[i]);
  return 0; }
