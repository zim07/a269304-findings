// fac.h: 64-bit factoring helpers (Miller-Rabin deterministic for n < 3.3e24, Pollard-Brent rho), gpf, step.
#pragma once
#include <stdint.h>
typedef unsigned __int128 u128; typedef uint64_t u64;
static inline u64 mulmod(u64 a,u64 b,u64 m){return (u128)a*b%m;}
static u64 powmod(u64 a,u64 e,u64 m){u64 r=1;a%=m;while(e){if(e&1)r=mulmod(r,a,m);a=mulmod(a,a,m);e>>=1;}return r;}
static int isprime(u64 n){ if(n<2)return 0; static const u64 sp[]={2,3,5,7,11,13,17,19,23,29,31,37};
  for(int i=0;i<12;i++){if(n%sp[i]==0)return n==sp[i];}
  if(n<1369) return 1;
  u64 d=n-1;int s=0;while(!(d&1)){d>>=1;s++;}
  int nb = n<3215031751ULL?4:12;
  for(int i=0;i<nb;i++){u64 x=powmod(sp[i],d,n); if(x==1||x==n-1)continue; int ok=0; for(int r=1;r<s;r++){x=mulmod(x,x,n); if(x==n-1){ok=1;break;}} if(!ok)return 0;}
  return 1;}
static u64 gcd64(u64 a,u64 b){while(b){u64 t=a%b;a=b;b=t;}return a;}
static u64 rho(u64 n){ if(n%2==0)return 2; for(u64 c=1;;c++){ u64 x=2,y=2,d=1,q=1,ys=2; u64 m=128; u64 r=1;
  do{ x=y; for(u64 i=0;i<r;i++) y=(mulmod(y,y,n)+c)%n; u64 k=0; do{ ys=y; for(u64 i=0;i<m && i<r-k;i++){ y=(mulmod(y,y,n)+c)%n; q=mulmod(q, x>y?x-y:y-x, n);} d=gcd64(q,n); k+=m;}while(k<r && d==1); r<<=1;}while(d==1);
  if(d==n){ do{ ys=(mulmod(ys,ys,n)+c)%n; d=gcd64(x>ys?x-ys:ys-x,n);}while(d==1);} if(d!=n) return d; } }
static u64 gpf_rec(u64 n){ if(n==1)return 1; if(isprime(n))return n; u64 d=rho(n); u64 a=gpf_rec(d), b=gpf_rec(n/d); return a>b?a:b; }
static const unsigned smallp[]={2,3,5,7,11,13,17,19,23,29,31,37,41,43,47,53,59,61,67,71,73,79,83,89,97,101,103,107,109,113,127,131,137,139,149,151,157,163,167,173,179,181,191,193,197,199,211,223,227,229,233,239,241,251,257,263,269,271,277,281,283,293,307,311,313,317,331,337,347,349,353,359,367,373,379,383,389,397,401,409,419,421,431,433,439,443,449,457,461,463,467,479,487,491,499,503,509,521,523,541,547,557,563,569,571,577,587,593,599,601,607,613,617,619,631,641,643,647,653,659,661,673,677,683,691,701,709,719,727,733,739,743,751,757,761,769,773,787,797,809,811,821,823,827,829,839,853,857,859,863,877,881,883,887,907,911,919,929,937,941,947,953,967,971,977,983,991,997};
static u64 gpf(u64 n){ u64 best=1; if(n<=1) return 1;
  for(unsigned i=0;i<sizeof(smallp)/sizeof(smallp[0]);i++){ u64 p=smallp[i]; if(p*p>n) break; if(n%p==0){best=p; do n/=p; while(n%p==0);} }
  if(n>1){ if(n<994009ULL) return n>best?n:best; u64 g=gpf_rec(n); if(g>best)best=g;} return best; }
static inline u64 step(u64 n){ return n+n/gpf(n)+1; }
