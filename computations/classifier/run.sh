#!/bin/bash
# feature extraction: 7 orbit families (mode 0) + 2 controls near the orbit of 1 (mode 1 = R1, mode 2 = R2); 4 at a time
cd "$(dirname "$0")"
{
for a in 1 336798560 99979167389 99986238743 99987938086 99989261175 99999498488; do echo "$a 0"; done
echo "1 1"; echo "1 2"
} | xargs -P 4 -L 1 sh -c 's=$(date +%s); ./feat2 $0 1e15 1e17 $1 $((12345+$1)) data/m$1_$0.bin 2> data/m$1_$0.log; echo "time $(( $(date +%s)-s )) s" >> data/m$1_$0.log'
