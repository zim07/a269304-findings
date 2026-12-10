# Computation report (agent A), A269304 orbits. All files in scratch/compute/.

Tools: `fac.h` (MR + Pollard-Brent gpf for u64), `sieve.h` (segmented gpf sieve, checked vs trial division
by `testsieve`), `lns.c` (least non-merging start: exit set above B, heap-walk of all trunks with union-find,
descending DP), `brute.c` (direct check), `orbstat.c` (per-decade orbit statistics), `pairs.c` (random pairs).
Compile: `gcc -O2 -o lns lns.c -lm` (pairs: add `-fopenmp`).
Validation: `./brute 600000 1e6` and `./lns 600000 1e7 6e5 1e6 2e6` agree (least failing 524288 = 2^19, 31 failures).

## Task 1: least start not meeting the orbit of 1 (DONE for B = 1e9)
`./lns 1000000000 1e14 4e8 1e10 1e12` (28 s, ~0.7 GB) -> `lns_1e9.log`.
- Starts n <= 1e9 have only 60251 distinct exits above 1e9 (true count; classes.c overcounts because it gives
  two n with the same exit value different labels). Distinct exits above B for all n <= B:
  B=1e3..1e10: 14, 42, 178, 685, 2867, 12871, 60251, 291508  (growth ~x^0.6-0.68 per decade).
- Heap-walk of these 60251 trunks: live trunks 3 at 1e10, 3 at 1e11, 2 at 1e12, 2 at 1e13, 2 at 1e14.
- **Least start whose orbit does not meet orbit(1) at or below C is 336798560, for every C = 1e10 ... 1e14**
  (and, since 336798560 does not meet 1 below 1e18 [pair.c], for every C in [1e10, 1e18]).
  All starts < 336798560 meet orbit(1) below 1e10.
- Failing starts at C = 1e10: 989,376 starts <= 4e8 and 182,929,406 starts <= 1e9 (18.3% of all starts <= 1e9!).
  Grouped by trunk at C = 1e10: two trunks besides 1's:
    * trunk of 336798560 (exit above 1e10: 10023434961): 989,376 starts <= 4e8, 176,121,059 <= 1e9;
    * trunk of 771875000 (exit 10000863349): 0 starts <= 4e8, 6,808,347 <= 1e9;
      it merges with the 336798560 trunk at 133355324701 (the "reference exit above 133355324701" of brief §5).
  At C = 1e12 only one non-1 trunk is left (336798560's), holding all 182,929,406 failing starts <= 1e9.
  So among all starts <= 1e9 there are exactly two classes up to 1e14: orbit(1) and orbit(336798560).
- Coalescence speed (`lns2`, prints live trunks every 10^(1/8)): the 60251 trunks crossing 1e9 drop to
  18 at 1.33e9, 7 at 1.78e9, 4 at 3.16e9, 3 at 4.2e9 (3 until 1e11, 2 from 1.78e11 on).

## Task 3 (partial): surviving trunks for all starts <= B
- B = 1e10: `./lns 10000000000 1e18 4e8 1e12 1e14 1` (241 s) -> `lns_1e10_B.log`. 291508 trunks cross 1e10;
  live: 4 at 1e11, **2 from 1e12 up to 1e18** = trunks of 1 and 336798560 (exit of the non-1 trunk above 1e12
  is 1000125989545, same as in the B=1e9 run). So every start <= 1e10 meets orbit(1) or orbit(336798560)
  below 1e12, and these two stay disjoint to 1e18 (rechecks pair.c).
- B = 1e11: STOPPED (paused by coordinator before Phase A finished; log `lns2_1e11.log` empty).
  Resume: `cd scratch/compute && OMP_NUM_THREADS=6 ./lns2 100000000000 1e18 4e8 1e13 1e15 1 > lns2_1e11.log 2>&1`
  (Bash run_in_background; expected ~1 min Phase A + few min Phase B; <1 GB).
  Key question: are there still only 2 live trunks at 1e13 for all starts <= 1e11? (Task 2 data below suggest maybe not.)

## Task 2 (partial): random pairs a,b uniform in [X,2X], fraction merged by f·X
`./runpairs.sh` (6 OpenMP threads; seed 7) -> `pairs_<X>.txt` (cols: a b meet(0=none) clock_a clock_b).
```
X     N     <=1.33X  <=2X    <=3.16X  <=10X   <=100X
1e8   2000  0.0140   0.1590  0.4475   0.5995  1.0000
1e9   2000  0.0075   0.0815  0.2260   0.3685  0.3685
1e10  1200  0.0033   0.0375  0.0967   0.3533  0.5133
1e11   800  0.0013   0.0238  0.0612   0.0850  0.1388
1e12   500  0.0020   0.0080  0.0220   0.0460    -   (LIM 10X)
1e13   300  0.0000   0.0000  0.0067   0.0100    -   (LIM 10X)
```
Reading: random pairs fall into a few giant trunks; P(merge by 100X) = sum of squared class fractions at 100X.
At 1e9 that is 0.37 (three trunks 1 / 336798560 / 771875000, none merging in [1e10,1e11]). The merge fraction
within one or two decades falls steeply with X (0.60 -> 0.37 -> 0.35 -> 0.085 -> 0.046 -> 0.010 by 10X),
i.e. at larger X many more classes survive two decades. Not yet fitted; needs the B=1e11 run to reconcile.
Orbit-of-1 calibration (`orbstat`): steps per decade 2440 (1e6), 5622, 12351, 24032 (1e9), 49168, 95878,
176415, 326513, 587923 (1e14): grows ~x^0.27-0.30; mean gap ~x^0.70-0.72; geometric-mean gap ~x^0.34-0.35.
Naive coincidence heuristic N_dec^2/(core size of decade) gives ~0.2/d per decade at 1e9, ~0.004/d at 1e13
(d = image density in the core, not yet measured), i.e. decay ~x^-0.42 rather than x^-0.26.

## Task 4 (DONE, no invariant): `./orbstat 1 1e15`, `./orbstat 336798560 1e15` -> `orb1_1e15.log`, `orbB_1e15.log`
Per-decade statistics of the two orbits (residues of terms mod 3,4,5,7,8,9,11,13,16; P mod 6 and mod 4;
v2(x-1); cofactor parity, k mod 3; prime-term fraction; log x/log P) agree to sampling noise (~0.001) in every
decade up to 1e15, e.g. 1e14..1e15: P≡1 (6) 0.5306 vs 0.5299, k≡0 (3) 0.3531 vs 0.3530, prime terms 0.0632 vs 0.0633.
Both: terms never ≡ 2 mod 3 (core 1,3 mod 6 is absorbing), x≡1 mod q has frequency ~2/q. Clocks at 1e15:
1282587 (orbit 1) vs 1238739. No separating statistic found.

## Not started: image-density sampling (imgdens), Task 5 (R1.H1 data), B = 1e12 lineage run.

## STATE AT PAUSE (2026-12-07 ~14:40)
No processes running (lns2 B=1e11 and a wait-loop were stopped). Only the B=1e11 run needs resuming (command above).
Next steps planned: (1) resume B=1e11; (2) if >2 trunks survive at 1e13, find their least starts/heights;
(3) measure image density d(x) by sampling (factor v-1, test divisors d with d-1 prime and gpf((v-1)/d) <= d-1);
(4) fit merge-hazard exponent; (5) optional Task 5.
