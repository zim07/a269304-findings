#!/bin/bash
# run_sweep2.sh: half-step start ranges [L,2L], L = 1.41421e9*2^k (k=0..10), N=20000, seed 200+k, to 300*L. -> logs/mz_h<k>.txt
cd "$(dirname "$0")"
for k in $(seq 0 10); do echo $k; done | xargs -P 6 -I{} bash -c 'k={}; L=$(python3 -c "print(int(1.41421356e9*2**$k))"); ./mz 20000 $((200+k)) $L $((2*L)) $((300*L)) > logs/mz_h$k.txt 2>&1 && ./feat m < logs/mz_h$k.txt > logs/fm_h$k.txt'
echo done > logs/run_sweep2.done
