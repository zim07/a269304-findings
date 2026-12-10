#!/bin/bash
# round 2: feature set 2 (feat3 = feat2.c with -DFSET=2) for the 7 families, plus control R3 (step^K of random r near
# the orbit-of-1 terms; K = 10 and K = 100) with feature set 1. 4 jobs at a time.
cd "$(dirname "$0")"
{
for a in 1 336798560 99979167389 99986238743 99987938086 99989261175 99999498488; do echo "./feat3 $a 0 data/s2_$a"; done
echo "./feat2 1 3 data/m3k10_1 10"; echo "./feat2 1 3 data/m3k100_1 100"
} | xargs -P 4 -L 1 sh -c 's=$(date +%s); $0 $1 1e15 1e17 $2 777 $3.bin $4 2> $3.log; echo "time $(( $(date +%s)-s )) s" >> $3.log'
