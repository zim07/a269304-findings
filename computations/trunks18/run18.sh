#!/bin/bash
# Independent pairwise-disjointness check of the 18 trunk representatives up to 1e18 (walk18 + orbit, pair.c's factoring code).
# Starts: the 7 B=1e11 representatives, then for the 11 new B=1e12 trunks the least element of the backward tree
# of the trunk's least exit above 1e12 (preim17.txt). Limited to 9 cores.
cd "$(dirname "$0")"
gcc -O2 -o orbit orbit.c && gcc -O2 -o walk18 walk18.c
time taskset -c 0-8 ./walk18 1000000000000000000 $(cat starts18.txt)
