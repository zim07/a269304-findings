// imgdens.c kmin kmax S : for each decade [10^k,10^(k+1)), sample S uniform odd y and test whether y is an
// image of step (has a preimage x>=1). Prints per decade: k, samples, images, and image counts per class mod 60.
// y is an image iff y=3 (x=1) or some divisor d>=3 of n=y-1 has p=d-1 prime and gpf(n/d) <= p.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../compute/fac.h"
static int fac_rec(u64 n,u64*o,int k){ if(n==1)return k; if(isprime(n)){o[k++]=n;return k;} u64 d=rho(n); k=fac_rec(d,o,k); return fac_rec(n/d,o,k);}
static int factor(u64 n,u64*pr,int*ex){ u64 f[80]; int k=0;
  for(u64 p=2;p<1000&&p*p<=n;p++) while(n%p==0){f[k++]=p;n/=p;}
  if(n>1) k=fac_rec(n,f,k);
  for(int i=1;i<k;i++){u64 v=f[i];int j=i-1;while(j>=0&&f[j]>v){f[j+1]=f[j];j--;}f[j+1]=v;}
  int m=0; for(int i=0;i<k;i++){ if(m&&pr[m-1]==f[i]) ex[m-1]++; else {pr[m]=f[i];ex[m]=1;m++;} } return m; }
static int is_image(u64 y){ if(y==3) return 1; if(y<3) return 0; u64 n=y-1; u64 pr[64]; int ex[64]; int m=factor(n,pr,ex);
  int e[64]; memset(e,0,sizeof e); // e = exponents of d
  for(;;){ // enumerate divisors d = prod pr^e
    u64 d=1; for(int i=0;i<m;i++) for(int t=0;t<e[i];t++) d*=pr[i];
    if(d>=3){ u64 p=d-1; if(isprime(p)){ u64 g=1; for(int i=m-1;i>=0;i--) if(ex[i]-e[i]>0){g=pr[i];break;} if(g<=p) return 1; } }
    int i=0; while(i<m && e[i]==ex[i]){e[i]=0;i++;} if(i==m) break; e[i]++; }
  return 0; }
static inline u64 sm(u64*s){u64 z=(*s+=0x9E3779B97F4A7C15ULL); z=(z^(z>>30))*0xBF58476D1CE4E5B9ULL; z=(z^(z>>27))*0x94D049BB133111EBULL; return z^(z>>31);}
int main(int argc,char**argv){ int kmin=atoi(argv[1]),kmax=atoi(argv[2]); long S=atol(argv[3]);
  for(int k=kmin;k<=kmax;k++){ u64 lo=1; for(int i=0;i<k;i++) lo*=10; u64 span=9*lo; long img=0, cls[60]; memset(cls,0,sizeof cls); long tot[60]; memset(tot,0,sizeof tot);
    #pragma omp parallel
    { long li=0, lc[60]={0}, lt[60]={0}; u64 st=0x1234567ULL+k*7919+ (u64)__builtin_ia32_rdtsc();
      #pragma omp for
      for(long s=0;s<S;s++){ u64 y=lo+(sm(&st)%span); y|=1; int c=(int)(y%60); lt[c]++; if(is_image(y)){li++; lc[c]++;} }
      #pragma omp critical
      { img+=li; for(int c=0;c<60;c++){cls[c]+=lc[c]; tot[c]+=lt[c];} } }
    printf("k %d S %ld images %ld frac %.5f |",k,S,img,(double)img/S);
    for(int c=1;c<60;c+=2) printf(" %ld/%ld",cls[c],tot[c]); printf("\n"); fflush(stdout); }
}
