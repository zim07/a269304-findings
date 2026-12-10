#!/bin/bash
# one-decade pair merge probability at several scales (6 threads)
export OMP_NUM_THREADS=6
for spec in "1e8 2000" "1e9 2000" "1e10 1200" "1e11 800" "1e12 500" "1e13 300"; do
  set -- $spec; X=$1; N=$2; LIM=$(python3 -c "print('%d'%(100*float('$X')) if float('$X')<=1e11 else '%d'%(10*float('$X')))")
  ./pairs $X $N $LIM 7 > pairs_$X.txt
  echo "done $X $N LIM=$LIM $(date +%T)"
done
