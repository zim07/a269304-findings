// preim.c B BUDGET E_1 ... E_k : for each exit E (> B), list its preimages n <= B (step(n) = E) and explore the
// backward tree of E restricted to numbers <= B (DFS over preimages), up to BUDGET nodes; print its size and
// least element (exact if the DFS finished). Preimages of m: m - 1 = c (p + 1), p prime, gpf(c) <= p, n = p c
// (plus n = 1 for m = 3). Factoring code: gpf_indep.h.
#include <stdio.h>
#include <stdlib.h>
#include "gpf_indep.h"
typedef unsigned long long ull;
static int factor(u64 n,u64*f){ int k=0; for(u64 p=2;p<1000&&p*p<=n;p++) while(n%p==0){f[k++]=p;n/=p;}
  if(n>1){ u64 st[64]; int sn=0; st[sn++]=n; while(sn){ u64 x=st[--sn]; if(x==1) continue; if(isprime(x)){f[k++]=x;continue;} u64 d=rho(x); st[sn++]=d; st[sn++]=x/d; } } return k; }
static int cmpu(const void*a,const void*b){u64 x=*(u64*)a,y=*(u64*)b;return x<y?-1:x>y;}
static int preimages(u64 m,u64 lim,u64*out){ int no=0; if(m==3&&lim>=1) out[no++]=1; if(m<4) return no;
  u64 f[80]; int k=factor(m-1,f); qsort(f,k,8,cmpu); u64 pr[40]; int ex[40], np=0;
  for(int i=0;i<k;i++){ if(np&&pr[np-1]==f[i]) ex[np-1]++; else {pr[np]=f[i]; ex[np]=1; np++;} }
  int e[40]={0};
  for(;;){ u64 d=1; for(int i=0;i<np;i++) for(int j=0;j<e[i];j++) d*=pr[i];
    if(d>=3){ u64 p=d-1, c=(m-1)/d; if(isprime(p) && gpf(c)<=p){ u128 n=(u128)p*c; if(n<=lim) out[no++]=(u64)n; } }
    int i=0; while(i<np&&e[i]==ex[i]){e[i]=0;i++;} if(i==np) break; e[i]++; }
  return no; }
int main(int argc,char**argv){ u64 B=strtoull(argv[1],0,10); u64 BUD=strtoull(argv[2],0,10);
  u64 *stk=malloc(8*(BUD+100000));
  for(int a=3;a<argc;a++){ u64 E=strtoull(argv[a],0,10); u64 pre[4096]; int np=preimages(E,B,pre);
    printf("exit %llu: %d preimage(s) <= B:",(ull)E,np); for(int i=0;i<np;i++){ printf(" %llu",(ull)pre[i]); if(step(pre[i])!=E) printf("(BAD)"); } printf("\n");
    u64 sn=0, cnt=0, mn=UINT64_MAX; for(int i=0;i<np;i++) stk[sn++]=pre[i]; int done=1;
    while(sn){ u64 x=stk[--sn]; cnt++; if(x<mn) mn=x; if(cnt>=BUD){done=0;break;} u64 q[4096]; int nq=preimages(x,x,q); for(int i=0;i<nq;i++) stk[sn++]=q[i]; }
    printf("  backward tree (<= B): %s %llu nodes, least element %llu\n",done?"complete,":"INCOMPLETE (budget hit),",(ull)cnt,(ull)mn); fflush(stdout); }
  return 0; }
