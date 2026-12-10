// brute.c B C : least start <=B whose orbit has no common term with orbit(1) at or below C; count of failures.
#include <stdio.h>
#include "fac.h"
#include <stdlib.h>
static int cmp(const void*a,const void*b){u64 x=*(u64*)a,y=*(u64*)b;return x<y?-1:x>y;}
int main(int argc,char**argv){ u64 B=strtoull(argv[1],0,10), C=(u64)strtod(argv[2],0);
  u64 *o=malloc(8*10000000); u64 no=0; u64 x=1; while(x<=C){o[no++]=x; x=step(x);} 
  u64 first=0,cnt=0; for(u64 s=1;s<=B;s++){ u64 y=s; int ok=0; while(y<=C){ if(bsearch(&y,o,no,8,cmp)){ok=1;break;} y=step(y);} if(!ok){cnt++; if(!first)first=s;} }
  printf("B=%llu C=%llu: least failing %llu, #failing %llu\n",(unsigned long long)B,(unsigned long long)C,(unsigned long long)first,(unsigned long long)cnt); }
