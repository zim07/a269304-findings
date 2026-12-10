#!/bin/bash
# Independent check (pair.c) that the 7 trunk representatives from lns2 B=1e11 are pairwise disjoint up to 1e18.
R="1 336798560 100019358861 100000076965 100001283451 100000878531 100000348603"
set -- $R; arr=("$@"); jobs=()
for ((i=0;i<7;i++)); do for ((j=i+1;j<7;j++)); do echo "${arr[i]} ${arr[j]}"; done; done > pairs.list
cat pairs.list | xargs -P 8 -L 1 sh -c '../pair "$0" "$1" 1000000000000000000 > "p_$0_$1.log" 2>&1'
grep -H "MEET\|no meeting" p_*.log
