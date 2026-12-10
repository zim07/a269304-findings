// orbstat.c START LIMIT : statistics of the orbit of START per decade (and per half decade for clock).
// Prints: clock at each 10^(k/2), mean gap per decade, and residue / label statistics per decade (for invariant hunt).
#include <stdio.h>
#include <math.h>
#include "fac.h"
#include <stdlib.h>
typedef unsigned long long ull;
#define NM 9
static const int MODS[NM]={3,4,5,7,8,9,11,13,16};
int main(int argc,char**argv){ u64 x=strtoull(argv[1],0,10), L=(u64)strtod(argv[2],0);
  u64 clk=0; double nexthalf=10; int dec=0; { u64 t=x; while(t>=10){t/=10;dec++;} }
  u64 res[NM][16]={{0}}; u64 gp6[6]={0}, gp4[4]={0}, v2c[8]={0}, kpar[2]={0}, k3[3]={0}, kone=0, n=0; double su=0, slg=0; u64 dstart=x, dclk=0;
  u64 decend=1; for(int i=0;i<=dec;i++) decend*=10;
  while(x<=L){ u64 p=gpf(x), k=x/p, y=x+k+1;
    // stats of the term x
    for(int m=0;m<NM;m++) res[m][x%MODS[m]]++;
    gp6[p%6]++; gp4[p%4]++; { u64 t=x-1; int v=t?__builtin_ctzll(t):7; if(v>7)v=7; v2c[v]++; } kpar[k&1]++; k3[k%3]++; if(k==1)kone++; n++;
    su+=log((double)x)/log((double)p>1?(double)p:2.0); slg+=log((double)(y-x))/log((double)x);
    x=y; clk++;
    while((double)x>nexthalf){ printf("clock %llu at x>%.3g\n",(ull)clk,nexthalf); nexthalf*=sqrt(10.0); }
    if(x>=decend){ // end of a decade: print stats
      printf("DEC 1e%d..1e%d: steps %llu meangap %.4g  mean log(gap)/log(x) %.4f  mean u=log x/log P %.3f  P%%6=1:%.4f  P%%4=1:%.4f  k odd %.4f k%%3=0 %.4f prime-terms %.4f\n",dec,dec+1,(ull)n,(double)(x-dstart)/n,slg/n,su/n,(double)gp6[1]/n,(double)gp4[1]/n,(double)kpar[1]/n,(double)k3[0]/n,(double)kone/n);
      printf("  v2(x-1): "); for(int v=0;v<8;v++) printf("%.4f ",(double)v2c[v]/n); printf("\n");
      for(int m=0;m<NM;m++){ printf("  mod %2d: ",MODS[m]); for(int r=0;r<MODS[m];r++) printf("%.4f ",(double)res[m][r]/n); printf("\n"); }
      fflush(stdout);
      for(int m=0;m<NM;m++) for(int r=0;r<16;r++) res[m][r]=0; for(int i=0;i<6;i++)gp6[i]=0; for(int i=0;i<4;i++)gp4[i]=0; for(int i=0;i<8;i++)v2c[i]=0; kpar[0]=kpar[1]=0; k3[0]=k3[1]=k3[2]=0; kone=0; n=0; su=0; slg=0; dstart=x;
      while(x>=decend){ decend*=10; dec++; } }
  }
  printf("final clock %llu at x=%llu\n",(ull)clk,(ull)x); }
