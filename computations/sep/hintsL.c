// hintsL.c a X : like hints.c, but every prime q >= BIG = 17180131329 is followed by a Lucas certificate:
// a m r1 e1 [cert r1] ... rm em [cert rm]  (r_i the distinct primes of q-1, a a primitive root).
#include <stdio.h>
#include <stdlib.h>
#include "../compute/fac.h"
#define BIG 17180131329ULL
static int fac_rec(u64 n,u64*o,int k){ if(n==1)return k; if(isprime(n)){o[k++]=n;return k;} u64 d=rho(n); k=fac_rec(d,o,k); return fac_rec(n/d,o,k);}
static int factor(u64 n,u64*f){ int k=0; for(u64 p=2;p<1000&&p*p<=n;p++) while(n%p==0){f[k++]=p;n/=p;} if(n>1) k=fac_rec(n,f,k); return k; }
static int cmpd(const void*a,const void*b){u64 x=*(u64*)a,y=*(u64*)b; return x<y?1:x>y?-1:0;}
static long ncert=0;
static void cert(u64 q){ if(q<BIG) return; ncert++;
  u64 f[80]; int k=factor(q-1,f); qsort(f,k,sizeof(u64),cmpd);
  u64 r[40]; int e[40], m=0; for(int i=0;i<k;i++){ if(m&&r[m-1]==f[i]) e[m-1]++; else {r[m]=f[i]; e[m]=1; m++;} }
  u64 a=2; for(;;a++){ if(powmod(a,(q-1)/2,q)!=q-1) continue; int ok=1; for(int i=0;i<m;i++) if(r[i]!=2 && powmod(a,(q-1)/r[i],q)==1){ok=0;break;} if(ok) break; }
  printf(" %llu %d",(unsigned long long)a,m);
  for(int i=0;i<m;i++){ printf(" %llu %d",(unsigned long long)r[i],e[i]); cert(r[i]); } }
int main(int argc,char**argv){ u64 a=strtoull(argv[1],0,10); u64 X=(u64)strtod(argv[2],0);
  u64 x=(a==1)?3:a; u64 f[80];
  while(x<=X){ int k=factor(x,f); qsort(f,k,sizeof(u64),cmpd); u64 p=f[0]; u64 c=x/p;
    printf("%llu %llu",(unsigned long long)x,(unsigned long long)p); cert(p);
    int i=1; while(c>p){ printf(" %llu",(unsigned long long)f[i]); cert(f[i]); c/=f[i]; i++; }
    printf("\n"); x=x+x/p+1; }
  printf("EXIT %llu\n",(unsigned long long)x); fprintf(stderr,"lucas certs: %ld\n",ncert); return 0; }
