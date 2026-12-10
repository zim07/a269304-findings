// feat.c : local arithmetic of merge vertices and of baseline vertices (A269304, T(x) = x + x/P(x) + 1).
// Preimages of y: y-1 = c(p+1), p prime, P(c) <= p, x = c p (plus x = 1 for y = 3). Odd preimage <=> c, p odd.
// depth(x) = length of the longest backward chain below x, capped at DCAP (0 = leaf = no preimage).
// K1(y) = #odd preimages with depth >= 1 (odd non-leaves), K2: depth >= 2, K3: depth >= 3; Kall = #all preimages.
// Modes:
//   feat m            < merge log (lines "M v x1 x2 s1 s2 n1 n2 k1 k2 b1 b2 live")  -> one "P" line per merge
//   feat s LO HI CNT SEED  : CNT uniform random odd y in [LO,HI]; one "Y" line per y, and one "P" line per unordered
//                       pair {x1 > x2} of odd preimages of y that both have depth >= 1
//   feat c            < merge log : verify T(x1)=T(x2)=v and T^k_i(s_i)=v (clock check), prints OK/BAD per line
// Output columns are documented by the header lines "#Y ..." and "#P ..." it prints first.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "fac.h"
typedef unsigned long long ull;
#define DCAP 3
typedef struct{ u64 p[20]; int e[20]; int n; } Fac;
static int cmpu(const void*a,const void*b){u64 x=*(u64*)a,y=*(u64*)b;return x<y?-1:x>y;}
static void factor(u64 n, Fac*F){ u64 f[80]; int k=0;
  for(unsigned i=0;i<sizeof(smallp)/sizeof(smallp[0]);i++){ u64 p=smallp[i]; if(p*p>n) break; while(n%p==0){f[k++]=p;n/=p;} }
  if(n>1){ u64 st[64]; int sn=0; st[sn++]=n; while(sn){ u64 x=st[--sn]; if(x==1) continue; if(x<994009ULL||isprime(x)){f[k++]=x;continue;} u64 d=rho(x); st[sn++]=d; st[sn++]=x/d; } }
  qsort(f,k,8,cmpu); F->n=0; for(int i=0;i<k;i++){ if(F->n&&F->p[F->n-1]==f[i]) F->e[F->n-1]++; else {F->p[F->n]=f[i]; F->e[F->n]=1; F->n++;} } }
// enumerate preimages of y; oddonly: only odd ones. returns count; fills x[], pp[] (gpf), cc[] (cofactor)
static int preim(u64 y, int oddonly, u64*x, u64*pp, u64*cc, int maxn){
  int no=0; if(y==3 && !oddonly){ if(no<maxn){x[no]=1;pp[no]=1;cc[no]=1;} no++; }
  if(y<4) return no;
  Fac F; factor(y-1,&F); int e[20]={0};
  int v2 = (F.n&&F.p[0]==2)?F.e[0]:0;
  if(oddonly){ if(v2==0) return no; e[0]=v2; }      // odd preimage: d = p+1 must carry all factors 2 of y-1
  for(;;){ u64 d=1; for(int i=0;i<F.n;i++) for(int j=0;j<e[i];j++) d*=F.p[i];
    if(d>=3){ u64 p=d-1; if(isprime(p)){ u64 Pc=1; for(int i=F.n-1;i>=0;i--) if(e[i]<F.e[i]){Pc=F.p[i];break;}
        if(Pc<=p){ if(no<maxn){ x[no]=p*((y-1)/d); pp[no]=p; cc[no]=(y-1)/d; } no++; } } }
    int i=oddonly?1:0; if(oddonly && v2==0) break;
    while(i<F.n && e[i]==F.e[i]){ e[i]=0; i++; } if(i==F.n) break; e[i]++; }
  return no; }
static int depth(u64 x, int cap){ if(cap==0) return 0; u64 a[512],b[512],c[512]; int n=preim(x,0,a,b,c,512); if(n==0) return 0;
  if(n>512) n=512; int best=1; if(cap==1) return 1;
  for(int i=0;i<n;i++){ int d=1+depth(a[i],cap-1); if(d>best) best=d; if(best>=cap) break; } return best; }

// W_D(x) = number of D-step ancestors of x (W_0 = 1), capped recursion; used for the flow-weighted excess (mode w)
static void wts(u64 x, int D, u64*W){ // W[0..D]
  for(int i=0;i<=D;i++) W[i]=0; W[0]=1; if(D==0) return;
  u64 a[512],b[512],c[512]; int n=preim(x,0,a,b,c,512); if(n>512) n=512;
  W[1]=n; if(D==1) return;
  for(int i=0;i<n;i++){ u64 V[8]; wts(a[i],D-1,V); for(int k=1;k<=D;k++) W[k]+=V[k-1]; } }
static int v_p(u64 n,u64 p){ int k=0; if(n==0) return 0; while(n%p==0){n/=p;k++;} return k; }
static int Omega(u64 n){ Fac F; if(n<2) return 0; factor(n,&F); int s=0; for(int i=0;i<F.n;i++) s+=F.e[i]; return s; }
static double lgr(u64 a,u64 y){ return a<=1?0.0:log((double)a)/log((double)y); }
static void yfeat(u64 y, char*buf, int*K1o, int*K2o, int*K3o, int*Kallo, u64*xs1, u64*ps1, u64*cs1, int*dep1, int*n1){
  Fac F; factor(y-1,&F); int tau=1, Om=0; for(int i=0;i<F.n;i++){ tau*=F.e[i]+1; Om+=F.e[i]; }
  u64 Py1=F.n?F.p[F.n-1]:1;
  u64 xa[4096],pa[4096],ca[4096]; int Kall=preim(y,0,xa,pa,ca,4096);
  u64 xo[1024],po[1024],co[1024]; int Ko=preim(y,1,xo,po,co,1024); if(Ko>1024) Ko=1024;
  int K1=0,K2=0,K3=0; *n1=0;
  for(int i=0;i<Ko;i++){ int d=depth(xo[i],DCAP); if(d>=1){K1++; xs1[*n1]=xo[i]; ps1[*n1]=po[i]; cs1[*n1]=co[i]; dep1[*n1]=d; (*n1)++;} if(d>=2)K2++; if(d>=3)K3++; }
  sprintf(buf,"%llu %.4f %d %d %d %d %d %d %d %d %d %d %.4f %d %d %d %d",(ull)y,log10((double)y),(int)(y%60),v_p(y-1,2),v_p(y-1,3),v_p(y-1,5),v_p(y-1,7),
          tau,Om,F.n,lgr(Py1,y)>0?0:0,0,lgr(Py1,y-1),Kall,Ko,K1,K2);
  // (two placeholder zeros kept for column stability)
  char tmp[64]; sprintf(tmp," %d",K3); strcat(buf,tmp);
  *K1o=K1;*K2o=K2;*K3o=K3;*Kallo=Kall; }
// pair features for siblings x1 > x2 (p1 > p2), y = T(x1) = T(x2)
static void pfeat(u64 y,u64 x1,u64 p1,u64 c1,int d1,u64 x2,u64 p2,u64 c2,int d2,char*buf){
  u64 g=gcd64(p1+1,p2+1); u64 go=g; while(go%2==0) go/=2;
  u64 Pc1=gpf(c1), Pc2=gpf(c2); u64 Pq1=gpf((p1+1)>>v_p(p1+1,2)), Pq2=gpf((p2+1)>>v_p(p2+1,2));
  u64 a1[512],b1[512],e1[512]; int na1=preim(x1,0,a1,b1,e1,512); int na2=preim(x2,0,a1,b1,e1,512);
  sprintf(buf,"%llu %llu %llu %llu %llu %llu %.4f %.4f %.4f %.4f %d %d %d %d %d %d %d %d %d %d %llu %llu %.4f %.4f %.4f %.4f %d %d %d %d %d %d",
    (ull)x1,(ull)x2,(ull)p1,(ull)p2,(ull)c1,(ull)c2, lgr(p1,y),lgr(p2,y),lgr(c1,y),lgr(c2,y),
    c1>1&&isprime(c1), c2>1&&isprime(c2), Omega(c1), Omega(c2), v_p(p1+1,2), v_p(p2+1,2), v_p(p1+1,3), v_p(p2+1,3), v_p(p1+1,5), v_p(p2+1,5),
    (ull)g,(ull)go, c1>1?log((double)Pc1)/log((double)p1):0.0, c2>1?log((double)Pc2)/log((double)p2):0.0,
    lgr(Pq1,p1+1), lgr(Pq2,p2+1), d1,d2,na1,na2,(int)(x1%12),(int)(x2%12)); }
static const char *YH="#Y y log10y y%60 v2(y-1) v3 v5 v7 tau(y-1) Omega(y-1) omega(y-1) z0 z1 logP(y-1)/log(y-1) Kall Kodd K1 K2 K3";
static const char *PH="#P [Y columns] x1 x2 p1 p2 c1 c2 lp1 lp2 lc1 lc2 c1prime c2prime Om(c1) Om(c2) v2(p1+1) v2(p2+1) v3(p1+1) v3(p2+1) v5(p1+1) v5(p2+1) g=gcd(p1+1,p2+1) godd lPc1/lp1 lPc2/lp2 lPodd(p1+1) lPodd(p2+1) depth1 depth2 npre(x1) npre(x2) x1%12 x2%12 [merge mode adds: s1 s2 n1 n2 k1 k2 b1 b2 live]";
static u64 sm; static u64 rnd(){u64 z=(sm+=0x9E3779B97F4A7C15ULL); z=(z^(z>>30))*0xBF58476D1CE4E5B9ULL; z=(z^(z>>27))*0x94D049BB133111EBULL; return z^(z>>31);}
int main(int argc,char**argv){
  if(argc<2){fprintf(stderr,"usage: feat m|s|c ...\n");return 1;}
  char line[1024], yb[512], pb[1024]; u64 xs[1024],ps[1024],cs[1024]; int dp[1024],n1,K1,K2,K3,Kall;
  if(argv[1][0]=='c'){ while(fgets(line,sizeof line,stdin)){ ull v,x1,x2,s1,s2,k1,k2; unsigned a,b;
      if(sscanf(line,"M %llu %llu %llu %llu %llu %u %u %llu %llu",&v,&x1,&x2,&s1,&s2,&a,&b,&k1,&k2)!=9) continue;
      int ok = (x1==0||step(x1)==v) && (x2==0||step(x2)==v) && x1!=x2;
      u64 z=s1; for(ull i=0;i<k1;i++) z=step(z); ok &= (z==v); z=s2; for(ull i=0;i<k2;i++) z=step(z); ok &= (z==v);
      printf("%s %llu\n", ok?"OK":"BAD", v); } return 0; }
  if(argv[1][0]=='f'){ // factor numbers read from stdin: "n = p^e * ..."
    while(fgets(line,sizeof line,stdin)){ ull n; if(sscanf(line,"%llu",&n)!=1||n<2) continue; Fac F; factor(n,&F); printf("%llu =",n);
      for(int i=0;i<F.n;i++) printf(F.e[i]>1?" %llu^%d":" %llu",(ull)F.p[i],F.e[i]); printf("\n"); } return 0; }
  if(argv[1][0]=='g'){ int KM=argc>2?atoi(argv[2]):6;
    // Q4 path check for merges with both clocks <= KM: distinct greatest primes along both paths (terms before v), gcd of (P+1),
    // whether a preimage is prime. Output: "G v k1 k2 ndistinctP gcdAll gcdPair x1prime x2prime"
    while(fgets(line,sizeof line,stdin)){ ull v,x1,x2,s1,s2,k1,k2; unsigned a,b;
      if(sscanf(line,"M %llu %llu %llu %llu %llu %u %u %llu %llu",&v,&x1,&x2,&s1,&s2,&a,&b,&k1,&k2)!=9) continue;
      if(x1==0||x2==0||k1>(ull)KM||k2>(ull)KM) continue;
      u64 P[64]; int np=0; u64 g=0; u64 st[2]={s1,s2}; ull kk[2]={k1,k2};
      for(int s=0;s<2;s++){ u64 z=st[s]; for(ull i=0;i<kk[s];i++){ u64 p=gpf(z); int seen=0; for(int j=0;j<np;j++) if(P[j]==p) seen=1; if(!seen&&np<64) P[np++]=p; g=gcd64(g,p+1); z=step(z);} }
      u64 p1=gpf(x1), p2=gpf(x2);
      printf("G %llu %llu %llu %d %llu %llu %d %d\n",v,k1,k2,np,(ull)g,(ull)gcd64(p1+1,p2+1),p1==x1,p2==x2); } return 0; }
  if(argv[1][0]=='o'){ u64 z=strtoull(argv[2],0,10), LO=(u64)strtod(argv[3],0), HI=(u64)strtod(argv[4],0); long STR=atol(argv[5]); int D=argc>6?atoi(argv[6]):4;
    // orbit terms y in [LO,HI] (every STR-th): "O y%60 Kall Kodd j  W-lists" ; j = index (0-based) of the true predecessor among odd preimages
    long cnt=0; u64 prev=0; while(z<=HI){ if(z>=LO && (cnt++ % STR)==0){ u64 y=z; u64 xa[1024],pa[1024],ca[1024]; int Kall=preim(y,0,xa,pa,ca,1024);
        int Ko=preim(y,1,xa,pa,ca,1024); if(Ko>1024) Ko=1024; int jj=-1; for(int i=0;i<Ko;i++) if(xa[i]==prev) jj=i;
        printf("O %d %d %d %d",(int)(y%60),Kall,Ko,jj); for(int i=0;i<Ko;i++){ u64 W[8]; wts(xa[i],D,W); printf(" "); for(int k=1;k<=D;k++) printf(k<D?"%llu,":"%llu",(ull)W[k]); } printf("\n"); }
      prev=z; z=step(z); } return 0; }
  if(argv[1][0]=='w'){ u64 LO=(u64)strtod(argv[2],0), HI=(u64)strtod(argv[3],0); long CNT=atol(argv[4]); sm=strtoull(argv[5],0,10); int D=argc>6?atoi(argv[6]):4;
    // one line per sampled odd y: "W y%60 Kall n  then for each odd preimage x: W1,W2,..,WD"
    for(long t=0;t<CNT;t++){ u64 y=LO+rnd()%(HI-LO+1); y|=1; u64 xa[1024],pa[1024],ca[1024]; int Kall=preim(y,0,xa,pa,ca,1024);
      int Ko=preim(y,1,xa,pa,ca,1024); if(Ko>1024) Ko=1024; printf("W %d %d %d",(int)(y%60),Kall,Ko);
      for(int i=0;i<Ko;i++){ u64 W[8]; wts(xa[i],D,W); printf(" "); for(int k=1;k<=D;k++) printf(k<D?"%llu,":"%llu",(ull)W[k]); }
      printf("\n"); } return 0; }
  printf("%s\n%s\n",YH,PH);
  if(argv[1][0]=='m'){ while(fgets(line,sizeof line,stdin)){ ull v,x1,x2,s1,s2,k1,k2,b1,b2,lv; unsigned a,b;
      if(sscanf(line,"M %llu %llu %llu %llu %llu %u %u %llu %llu %llu %llu %llu",&v,&x1,&x2,&s1,&s2,&a,&b,&k1,&k2,&b1,&b2,&lv)!=12) continue;
      if(x1==0||x2==0) continue;   // absorption of a start, not a sibling merge
      yfeat(v,yb,&K1,&K2,&K3,&Kall,xs,ps,cs,dp,&n1);
      u64 p1=gpf(x1), p2=gpf(x2); int d1=depth(x1,DCAP), d2=depth(x2,DCAP);
      pfeat(v,x1,p1,x1/p1,d1,x2,p2,x2/p2,d2,pb);
      {u64 A[8],B[8]; wts(x1,3,A); wts(x2,3,B); printf("P %s %s %llu %llu %u %u %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu\n",yb,pb,s1,s2,a,b,k1,k2,b1,b2,lv,(ull)A[1],(ull)A[2],(ull)A[3],(ull)B[1],(ull)B[2],(ull)B[3]);} fflush(stdout); }
    return 0; }
  if(argv[1][0]=='s'){ u64 LO=(u64)strtod(argv[2],0), HI=(u64)strtod(argv[3],0); long CNT=atol(argv[4]); sm=strtoull(argv[5],0,10);
    for(long t=0;t<CNT;t++){ u64 y=LO+rnd()%(HI-LO+1); y|=1;
      yfeat(y,yb,&K1,&K2,&K3,&Kall,xs,ps,cs,dp,&n1); printf("Y %s\n",yb);
      for(int i=0;i<n1;i++) for(int j=0;j<n1;j++) if(xs[i]>xs[j]){ pfeat(y,xs[i],ps[i],cs[i],dp[i],xs[j],ps[j],cs[j],dp[j],pb); {u64 A[8],B[8]; wts(xs[i],3,A); wts(xs[j],3,B); printf("P %s %s %llu %llu %llu %llu %llu %llu\n",yb,pb,(ull)A[1],(ull)A[2],(ull)A[3],(ull)B[1],(ull)B[2],(ull)B[3]);} } }
    return 0; }
  return 1; }
