#!/bin/bash
# run_orb18.sh: deep-sibling counts on the 18 surviving families (scratch/trunks18/starts18.txt) at [1e13, 1.03e13],
# plus a uniform sample at the same height. Outputs logs/o18_<start>.txt, logs/w_1e13.txt
cd "$(dirname "$0")"
./feat_o w 1e13 1.03e13 200000 13 4 > logs/w_1e13.txt &
tr ' ' '\n' < ../trunks18/starts18.txt | grep -v '^$' | xargs -P 3 -I{} bash -c './feat_o o {} 1e13 1.03e13 1 4 > logs/o18_{}.txt'
wait
echo done > logs/run_orb18.done
