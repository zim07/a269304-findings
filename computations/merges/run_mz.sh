#!/bin/bash
# run_mz.sh: production merge runs (8 in parallel). Output: logs/mz_L<range>_s<seed>.txt
cd "$(dirname "$0")"
./mz 20000 1 1e9 2e9 1e14   > logs/mz_L9_s1.txt  2>&1 &
./mz 20000 2 1e9 2e9 1e14   > logs/mz_L9_s2.txt  2>&1 &
./mz 20000 1 1e10 2e10 1e15 > logs/mz_L10_s1.txt 2>&1 &
./mz 20000 2 1e10 2e10 1e15 > logs/mz_L10_s2.txt 2>&1 &
./mz 20000 1 1e11 2e11 1e15 > logs/mz_L11_s1.txt 2>&1 &
./mz 20000 2 1e11 2e11 1e15 > logs/mz_L11_s2.txt 2>&1 &
./mz 10000 1 1e12 2e12 1e16 > logs/mz_L12_s1.txt 2>&1 &
./mz 10000 2 1e12 2e12 1e16 > logs/mz_L12_s2.txt 2>&1 &
wait
echo ALLDONE > logs/run_mz.done
