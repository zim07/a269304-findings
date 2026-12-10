// classes.c: for cutoff M, label each n<=M by the exit point of its orbit above M (first orbit value > M).
// Two starts have merged by M iff same exit. Report # distinct exits among starts <= N, and exits of 1.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
int main(int argc,char**argv){
  uint64_t M=strtoull(argv[1],0,10), N=strtoull(argv[2],0,10);
  uint32_t *g=calloc(M+1,4); // largest prime factor
  for(uint64_t p=2;p<=M;p++) if(!g[p]) for(uint64_t q=p;q<=M;q+=p) g[q]=p;
  g[1]=1;
  // exit[n] stored in place: reuse g? need both. store exit as uint64 in separate array for n<=M -> too big; store exit offset as uint32 index of exit class id
  uint32_t *cls=malloc((M+1)*4);
  uint64_t *exitv=malloc(sizeof(uint64_t)*(M/2+10)); uint32_t ncls=0;
  for(uint64_t n=M;n>=1;n--){
    uint64_t s=n+n/g[n]+1;
    if(s<=M) cls[n]=cls[s]; else { exitv[ncls]=s; cls[n]=ncls++; }
  }
  // count distinct classes among 1..N
  char *seen=calloc(ncls,1); uint64_t cnt=0;
  uint64_t c1=cls[1];
  uint64_t notone=0, firstbad=0;
  for(uint64_t n=1;n<=N;n++){ if(!seen[cls[n]]){seen[cls[n]]=1;cnt++;} if(cls[n]!=c1){notone++; if(!firstbad) firstbad=n;} }
  printf("ncls(all n<=M)=%u ",ncls); printf("M=%llu N=%llu distinct classes among starts<=N: %llu; starts not merged with 1: %llu; first such: %llu; exit of 1: %llu\n",
   (unsigned long long)M,(unsigned long long)N,(unsigned long long)cnt,(unsigned long long)notone,(unsigned long long)firstbad,(unsigned long long)exitv[c1]);
  return 0;
}
