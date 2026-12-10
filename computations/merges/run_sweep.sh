#!/bin/bash
# run_sweep.sh: start ranges [L,2L], L = 1e9*2^k (k=0..13), N=20000 random starts, seed 100+k, walk to 300*L.
# Output logs/mz_k<k>.txt ; 6 runs in parallel.
cd "$(dirname "$0")"
for k in $(seq 0 13); do echo $k; done | xargs -P 6 -I{} bash -c 'k={}; L=$(python3 -c "print(int(1e9*2**$k))"); ./mz 20000 $((100+k)) $L $((2*L)) $((300*L)) > logs/mz_k$k.txt 2>&1'
echo SWEEPDONE > logs/run_sweep.done
