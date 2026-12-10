// orbit.c START LIMIT : write the orbit START, step(START), ... up to and including the first term > LIMIT
// to stdout as raw u64 (native byte order). Uses gpf_indep.h (pair.c's factoring code).
#include <stdio.h>
#include <stdlib.h>
#include "gpf_indep.h"
int main(int argc,char**argv){ u64 x=strtoull(argv[1],0,10), L=strtoull(argv[2],0,10);
  enum{N=4096}; u64 buf[N]; int k=0;
  for(;;){ buf[k++]=x; if(k==N){ fwrite(buf,8,N,stdout); k=0; } if(x>L) break; u64 y=step(x); if(y<=x){fprintf(stderr,"overflow at %llu\n",(unsigned long long)x); return 1;} x=y; }
  fwrite(buf,8,k,stdout); return 0; }
