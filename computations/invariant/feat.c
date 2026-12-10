// feat.c a lo hi : walk orbit of a; for terms in [lo,hi] print histogram lines "name bin count".
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../compute/fac.h"
#define NF 15
static const char *nm[NF]={"x%64","x%81","x%25","x%49","x%11","x%13","p%12","p%5","p%7","c%64","c%27","v2(x-1)","c<50","logc/logx","x%12->x'%12"};
static const int nb[NF]={64,81,25,49,11,13,12,5,7,64,27,13,51,20,144};
static long H[NF][144];
int main(int argc,char**argv){ u64 x=strtoull(argv[1],0,10); double lo=strtod(argv[2],0), hi=strtod(argv[3],0);
  while((double)x<=hi){ u64 p=gpf(x), c=x/p, y=x+c+1;
    if((double)x>=lo){ int v=0; u64 t=x-1; while(t%2==0&&v<12){t/=2;v++;}
      int b[NF]={x%64,x%81,x%25,x%49,x%11,x%13,p%12,p%5,p%7,c%64,c%27,v,c<50?c:50,(int)(20*log((double)c)/log((double)x)),(int)((x%12)*12+y%12)};
      if(b[13]>19)b[13]=19; for(int f=0;f<NF;f++) H[f][b[f]]++; }
    x=y; }
  for(int f=0;f<NF;f++) for(int i=0;i<nb[f];i++) if(H[f][i]) printf("%s %d %ld\n",nm[f],i,H[f][i]); }
