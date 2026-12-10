// back.c e : backward tree of e under step (all x with step^k(x) = e); prints size, min, and count <= 1e10.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../compute/fac.h"
static int fac_rec(u64 n,u64*o,int k){ if(n==1)return k; if(isprime(n)){o[k++]=n;return k;} u64 d=rho(n); k=fac_rec(d,o,k); return fac_rec(n/d,o,k);}
static int factor(u64 n,u64*pr,int*ex){ u64 f[80]; int k=0;
  for(u64 p=2;p<1000&&p*p<=n;p++) while(n%p==0){f[k++]=p;n/=p;}
  if(n>1) k=fac_rec(n,f,k);
  for(int i=1;i<k;i++){u64 v=f[i];int j=i-1;while(j>=0&&f[j]>v){f[j+1]=f[j];j--;}f[j+1]=v;}
  int m=0; for(int i=0;i<k;i++){ if(m&&pr[m-1]==f[i]) ex[m-1]++; else {pr[m]=f[i];ex[m]=1;m++;} } return m; }
static u64 *st; static long sn, cap;
static void push(u64 x){ if(sn==cap){cap=cap?2*cap:1<<20; st=realloc(st,8*cap);} st[sn++]=x; }
int main(int argc,char**argv){ u64 e=strtoull(argv[1],0,10); push(e); long size=0; u64 mn=e;
  while(sn){ u64 y=st[--sn]; size++; if(y<mn) mn=y;
    if(y==3){ push(1); continue; } if(y<3) continue;
    u64 n=y-1; u64 pr[64]; int ex[64]; int m=factor(n,pr,ex); int ee[64]; memset(ee,0,sizeof ee);
    for(;;){ u64 d=1; for(int i=0;i<m;i++) for(int t=0;t<ee[i];t++) d*=pr[i];
      if(d>=3){ u64 p=d-1; if(isprime(p)){ u64 g=1; for(int i=m-1;i>=0;i--) if(ex[i]-ee[i]>0){g=pr[i];break;} if(g<=p){ u64 x=p*(n/d); if(step(x)!=y){fprintf(stderr,"BUG %llu %llu\n",(unsigned long long)x,(unsigned long long)y);return 1;} push(x);} } }
      int i=0; while(i<m && ee[i]==ex[i]){ee[i]=0;i++;} if(i==m) break; ee[i]++; } }
  printf("exit %llu: backward tree size %ld, least element %llu\n",(unsigned long long)e,size,(unsigned long long)mn); }
