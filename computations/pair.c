// pair.c a b LIMIT : merge-walk two orbits (both strictly increasing), report first common value or that none <= LIMIT.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
typedef unsigned __int128 u128; typedef uint64_t u64;
static u64 mulmod(u64 a,u64 b,u64 m){return (u128)a*b%m;}
static u64 powmod(u64 a,u64 e,u64 m){u64 r=1;a%=m;while(e){if(e&1)r=mulmod(r,a,m);a=mulmod(a,a,m);e>>=1;}return r;}
static int isprime(u64 n){ if(n<2)return 0; static const u64 sp[]={2,3,5,7,11,13,17,19,23,29,31,37};
  for(int i=0;i<12;i++){if(n%sp[i]==0)return n==sp[i];}
  u64 d=n-1;int s=0;while(!(d&1)){d>>=1;s++;}
  for(int i=0;i<12;i++){u64 x=powmod(sp[i],d,n); if(x==1||x==n-1)continue; int ok=0; for(int r=1;r<s;r++){x=mulmod(x,x,n); if(x==n-1){ok=1;break;}} if(!ok)return 0;}
  return 1;}
static u64 gcd(u64 a,u64 b){while(b){u64 t=a%b;a=b;b=t;}return a;}
static u64 rho(u64 n){ if(n%2==0)return 2; for(u64 c=1;;c++){ u64 x=2,y=2,d=1,q=1,ys=2; u64 m=128; u64 r=1;
  do{ x=y; for(u64 i=0;i<r;i++) y=(mulmod(y,y,n)+c)%n; u64 k=0; do{ ys=y; for(u64 i=0;i<m && i<r-k;i++){ y=(mulmod(y,y,n)+c)%n; q=mulmod(q, x>y?x-y:y-x, n);} d=gcd(q,n); k+=m;}while(k<r && d==1); r<<=1;}while(d==1);
  if(d==n){ do{ ys=(mulmod(ys,ys,n)+c)%n; d=gcd(x>ys?x-ys:ys-x,n);}while(d==1);} if(d!=n) return d; } }
static u64 gpf_rec(u64 n){ if(n==1)return 1; if(isprime(n))return n; u64 d=rho(n); u64 a=gpf_rec(d), b=gpf_rec(n/d); return a>b?a:b; }
static u64 gpf(u64 n){ u64 best=1; for(u64 p=2;p<1000 && p*p<=n;p++){ while(n%p==0){best=p;n/=p;} } if(n>1){u64 g=gpf_rec(n); if(g>best)best=g;} return best; }
static u64 step(u64 n){ return n+n/gpf(n)+1; }
int main(int argc,char**argv){ u64 a=strtoull(argv[1],0,10), b=strtoull(argv[2],0,10), L=strtoull(argv[3],0,10);
  u64 ia=0,ib=0; u64 nextrep=10;
  while(a!=b){ if(a<b){a=step(a);ia++;} else {b=step(b);ib++;}
    if((a<b?a:b)>L){ printf("no meeting <= %llu ; clocks %llu %llu values %llu %llu\n",(unsigned long long)L,(unsigned long long)ia,(unsigned long long)ib,(unsigned long long)a,(unsigned long long)b); return 0;}
    if(a>nextrep && b>nextrep){ printf("  passed %llu: clocks %llu %llu  lag %lld\n",(unsigned long long)nextrep,(unsigned long long)ia,(unsigned long long)ib,(long long)(ib-ia)); fflush(stdout); nextrep*=10; } }
  printf("MEET at %llu clocks %llu %llu\n",(unsigned long long)a,(unsigned long long)ia,(unsigned long long)ib); return 0; }
