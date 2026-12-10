#!/bin/bash
# round 3: third window H3 = [1e14, 1e15) as half 0 and H1 = [1e15, 1e16) as half 1 (feature set 1), 7 families
cd "$(dirname "$0")"
for a in 1 336798560 99979167389 99986238743 99987938086 99989261175 99999498488; do echo "$a"; done |
  xargs -P ${P:-4} -L 1 sh -c 's=$(date +%s); ./feat2s $0 1e14 1e16 0 1 data/h3_$0.bin 10 1e15 2> data/h3_$0.log; echo "time $(( $(date +%s)-s )) s" >> data/h3_$0.log'
