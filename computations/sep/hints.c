// hints.c a X : for each orbit term x <= X (starting at a; a=1 is replaced by step(1)=3),
// print "x p q1 q2 ..." where p = gpf(x) and q_i are primes (descending) dividing x/p until the
// cofactor is <= p. Last line: "EXIT e".
#include <stdio.h>
#include <stdlib.h>
#include "../compute/fac.h"
static int fac_rec(u64 n, u64 *out, int k){ if(n==1) return k; if(isprime(n)){out[k++]=n; return k;}
  u64 d=rho(n); k=fac_rec(d,out,k); return fac_rec(n/d,out,k); }
static int factor(u64 n, u64 *out){ int k=0;
  for(u64 p=2;p<1000 && p*p<=n;p++){ while(n%p==0){ out[k++]=p; n/=p; } }
  if(n>1) k=fac_rec(n,out,k); return k; }
static int cmpd(const void*a,const void*b){u64 x=*(u64*)a,y=*(u64*)b; return x<y?1:x>y?-1:0;}
int main(int argc,char**argv){ u64 a=strtoull(argv[1],0,10); u64 X=(u64)strtod(argv[2],0);
  u64 x = (a==1)?3:a; u64 f[80];
  while(x<=X){ int k=factor(x,f); qsort(f,k,sizeof(u64),cmpd); u64 p=f[0]; u64 c=x/p;
    printf("%llu %llu",(unsigned long long)x,(unsigned long long)p);
    int i=1; while(c>p){ if(i>=k || c%f[i]){fprintf(stderr,"bad\n");return 1;} printf(" %llu",(unsigned long long)f[i]); c/=f[i]; i++; }
    printf("\n"); x = x + x/p + 1; }
  printf("EXIT %llu\n",(unsigned long long)x); return 0; }
