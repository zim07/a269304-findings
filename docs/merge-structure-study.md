# MERGES.md: exact structure of merges between established orbit families (A269304)

> Published copy. Large raw outputs mentioned below (certificate lists such as `L1_1e13.txt`, merge logs, classifier histograms, the exit file) are in the companion Zenodo dataset (see the README). Other paths (`computations/priorwork/`, `computations/litcheck/`, raw downloads, the original workspace build helpers) refer to material that is not published. To build the Lean results, run `lake build` in `lean/`.

Study started 2026-12-09. Code and data: `computations/merges/` (logs in `computations/merges/logs/`). C + stdlib Python only, no Lean.
Every command below assumes `cd computations/merges` first.

## Progress
(checklist; each finished step lists command(s), inputs, outputs, one-line result. Resume at the first unchecked step.)

- [x] S0. Read REPORT.md, PRIOR_WORK.md (§2I/J/K/O, §6, §8), NOTES.md (hazard sections), board notes 1797160/1766513, `computations/hazard3/hz3.c`.
  Copied `computations/compute/fac.h` to `computations/merges/fac.h`.
- [x] S1. `mz.c` = copy of hz3.c that logs every merge (`M v x1 x2 s1 s2 n1 n2 k1 k2 b1 b2 live`, format in the file header).
  Build: `gcc -O2 -march=native -o mz mz.c -lm`. Test: `./mz 2000 5 1e8 2e8 1e10 > logs/test_mz.txt` vs `../hazard3/hz3 2000 5 1e8 2e8 1e10`:
  live counts at all marks identical, 1999 merges each; clocks verified with `./feat c < log` (40/40 OK, and the known
  old-old vertex 133355324701: clocks 85763/81364 OK).
- [x] S2. `feat.c` (modes: `m` merge features, `s` uniform baseline vertices + all sibling pairs, `w` preimage weights W_D for the
  excess theory, `o` same for orbit terms, `c` clock check). Build: `gcc -O2 -march=native -Wno-misleading-indentation -o feat feat.c -lm`.
  Test: `python3 brute_check.py` (brute force y in [1e5,2e5]): 3000/3000 vertices, Kall/Kodd/K1/K2/K3 all match.
  NOTE: background jobs must be started with the Bash tool's run_in_background (nohup inside a normal call gets killed).
- [x] S3a. Production runs `./run_mz.sh` (8 runs: N=20000 starts in [L,2L], L=1e9,1e10,1e11 (to 1e14/1e15/1e15), N=10000 at L=1e12 (to 1e16),
  seeds 1 and 2) -> `logs/mz_L{9,10,11,12}_s{1,2}.txt`. 10 s to ~10 min each. Result: established merges are few and mostly
  the SAME vertices in both seeds (51 of ~105 R>=3 events from L9-L11 duplicated): they are a property of the trunks, not of the sample.
- [x] S3b (all 14 runs finished 12:16). Sweep over start ranges for more distinct established merges: `./run_sweep.sh` (L = 1e9*2^k, k=0..13, N=20000, seed 100+k,
  to 300 L) -> `logs/mz_k<k>.txt`.
- [x] S4. Theory: predicted excess M over the hazard model from the local preimage structure.
  `for h in 10 12 14 16; do ./feat w 1e$h 1.2e$h 200000 $h 4 > logs/w_1e$h.txt; done; python3 -u mtheory.py logs/w_1e1{0,2,4,6}.txt > logs/mtheory_out.txt`
  Result: M_class60 = 2.3 (1e10), 2.7 (1e12), 2.85 (1e14), 3.2 (1e16) for 'uniform on depth>=D' (D=1..4 agree within ~5%); flow
  weights W_2..W_4 give 2.0-3.2. Measured M = 3.05 (95% 1.6-5.2, 1e12.5-1e17). => the x3 is reproduced by sibling-count overdispersion.
- [x] S4b. Model check on real orbit terms: `./feat o 1 1e12 1.2e12 1 4 > logs/o1_1e12.txt; ./feat o 336798560 1e12 1.2e12 1 4 > logs/oB_1e12.txt;
  python3 orbval.py logs/o1_1e12.txt logs/w_1e12.txt` (same for oB). Result: number of deep siblings of the orbit's own predecessor per
  term matches the deep-walker model (D=1: 3.44/3.62 obs vs 3.49 model; D=3: 1.23/1.31 vs 1.33); orbit class mix converges to the model
  (TV 0.13 -> 0.04 for D=1 -> 4); M with the real orbit classes 2.3 (D=1) -> 2.7 (D=4) at 1e12.
- [x] S4c. 18-family direct test (Q3): `./run_orb18.sh` (uses `feat_o` = copy of feat) -> `logs/o18_<start>.txt`, `logs/w_1e13.txt`;
  `python3 orb18.py > logs/orb18_out.txt`. Result: deep siblings per orbit term (depth>=3) 1.28-1.45 across the 18 families (2se ~0.1),
  homogeneity chi2 = 15.3 on 17 dof (D=1..4: 11.8-21.3, all < 27.6); model 1.25. No family lacks merge opportunities.
- [x] S5a (preliminary, 143 distinct R>=3 merges from L9-L12 + k0-k10): `for r in ...; do ./feat m < logs/mz_$r.txt > logs/fm_$r.txt; done`;
  `python3 mkbase.py 0 1 2000` -> `logs/bl_0.txt` (2000 odd y per merge window [0.97v,1.03v]); `python3 analyze.py > logs/analyze_out_v1.txt`;
  `python3 q14.py > logs/q14_out.txt` (also writes `merges_established.tsv`). Result: vs the flow-weighted pair baseline F3 only 1-2 of ~150
  feature values per data set reach |z|>=3, none replicated; all big deviations vs cruder baselines are the predicted size bias.
- [x] S5b. Rate replication: `python3 mfit.py logs/mz_L{9,10,11,12}_s1.txt logs/mz_k*.txt > logs/mfit_out.txt` (MLE of M per run over the
  established part, R>=3 to end, same lam as hazard3/fit.py). Result: per-run M 1.4-6.7 (small n) and 2.3-3.5 for the big runs; pooled
  M = 3.23 (224 merges, runs share trunks so not independent). Replicates M ~ 3 at heights 1e10-1e16.
- [x] S5c (done 12:20; outputs logs/analyze_out.txt, logs/q14_out.txt, logs/mfit_out.txt, merges_established.tsv). Final analysis with all runs (after k12, k13 and `run_sweep2.sh` (L = 1.414e9*2^k, k=0..10 -> logs/mz_h<k>.txt, fm_h<k>.txt) finish):
  rerun mkbase.py (4 chunks), analyze.py, q14.py, mfit.py. Result: 349 distinct established merges (R>=3; 80 with R>=10, 45 OLD(0.9));
  vs F3 baseline 0 replicated strong deviations for all 3 definitions; pooled M = 3.04 (424 merges).
- [x] S5/S6. Q1-Q4 results written below (Q4 path check: `feat g`, logs/q4_paths.txt; product identity and automatic facts in q14.py).
- [x] S7. Write-up complete; pointer appended to NOTES.md. STUDY FINISHED (stop rule: no candidate condition).

## Verdict
**Negative result for an exact condition; positive explanation of the x3.** The x3 excess of real merges over the hazard model is
reproduced, with no fitted parameter, by the exact local preimage statistics: a merge needs two distinct deep preimages of one vertex,
and the number of such preimages (set by the divisors d of y-1 with d-1 prime) is strongly overdispersed, which the hazard model
(uniform over images within classes mod 60) ignores. Predicted M = 2.3 (1e10), 2.7 (1e12), 2.85 (1e14), 3.2 (1e16), 3.4 (1e18); measured 3.05
(hazard3) and 3.04 (this study, 424 merges, 1e10-1e15). Real established merges look exactly like flow-weighted random sibling pairs: no feature deviates
(>= 2x, z >= 5, replicated), every "always" property is automatic, and all 18 surviving families have the same merge opportunities.
Confidence: high that no local exact condition at merge vertices exists (consistent with the redirection barrier).
Limits: only local features were tested (y, its preimages and their ancestry to 3 levels, ~150 feature values); very old merges are
few (80 with R >= 10, 17 with R >= 100), so effects below ~2x at R >= 100 would not be seen; heights <= 10^15.8 for merges, 10^18 for M.

## Data sets
- Merge logs (`mz.c`, a copy of `computations/hazard3/hz3.c` that records both preimages; all runs N random starts in [L, 2L], splitmix64):
  - `logs/mz_L{9,10,11}_s{1,2}.txt`: N=20000, L=1e9/1e10/1e11, to 1e14/1e15/1e15; `logs/mz_L12_s{1,2}.txt`: N=10000, L=1e12, to 1e16.
  - `logs/mz_k<k>.txt`: N=20000, L=1e9*2^k (k=0..13), seed 100+k, to 300 L. `logs/mz_h<k>.txt`: L=1.41421e9*2^k (k=0..10), seed 200+k, to 300 L.
  - Seeds 1 and 2 at the same L find mostly the SAME established merges (they are merges between the trunks that absorb almost
    the whole start range), so all analyses use DISTINCT merge vertices v (one record per v, the most established view kept).
- Per merge (`logs/fm_<run>.txt`, `feat m`; columns in the `#Y`/`#P` header of feat output and in `analyze.py`): y, both preimages
  x1 > x2, p_i = P(x_i), c_i = x_i/p_i, least starts s_i, family sizes n_i, clocks k_i, height b_i of the family's previous merge,
  live count, factorisation data of y-1 (v2, v3, v5, v7, tau, Omega, omega, log P(y-1)/log y), number of preimages of y (all / odd /
  odd non-leaf K1 / depth>=2 K2 / depth>=3 K3), depth of x_i (cap 3), number of 1-, 2-, 3-step ancestors W1..W3 of x_i, c_i prime,
  Omega(c_i), v2/v3/v5 of p_i+1, g = gcd(p1+1, p2+1), smoothness of c_i and p_i+1, x_i mod 12.
  Table of all distinct established merges with the factorisation of y-1: `merges_established.tsv` (written by `q14.py`).
- "Established" (both families old at the merge): **D1**: v >= 3*max(s1, s2) (both families contain a start <= v/3 and were apart
  until v); **D2**: v >= 10*max(s1, s2); **OLD(0.9)**: max(s1, s2) <= v^0.9 (the other agents' OLD(theta) with theta = 0.9).
- Disk: `computations/merges/` is ~460 MB, almost all in `logs/` (mz_*, fm_* merge logs and bl_* baselines); all regenerable with the Reproduce commands.
- Independent halves: distinct vertices split by a hash of v into A and B (seed-based splitting is useless, see above).
- Baselines (`mkbase.py`, `feat s`): for each established merge, 2000 uniform random odd y in [0.97 v, 1.03 v] (height matched),
  with all unordered pairs {x1 > x2} of odd non-leaf preimages. From these, per merge window:
  U = uniform over y with >= 2 odd non-leaf preimages, one random pair (the brief's uniform baseline);
  W = every pair, weight 1 (= y weighted by K1(K1-1)/2: two independent walkers uniform on odd non-leaves);
  W3 = pairs with both depth >= 3; F1 = pairs weighted W1(x1)W1(x2) (number of preimages); F3 = pairs weighted W3(x1)W3(x2)
  (3-step ancestors: the visit density of an orbit coming from far below, to 3 levels; the justified "two orbit-like walks" baseline).

## Q1: what established merges look like (measured)
**Counts** (distinct merge vertices, `logs/q14_out.txt`): 349 with R = v/max(s1,s2) >= 3 (hash halves A 171, B 178), 80 with R >= 10
(A 44, B 36), 45 OLD(0.9) (A 24, B 21), 17 with R >= 100; heights 10^9.55 .. 10^15.84 (median 10^13.3). Every record, with the
factorisation of y-1: `merges_established.tsv`.

**Shape** (quantiles over the 349; clocks, sizes and y/b over both sides):

| quantity | q25 | median | q75 | max |
|---|---|---|---|---|
| R = v/max(s1,s2) | 3.6 | 5.1 | 9.2 | 6130 |
| clock (steps since the family's least start) | 1.0e5 | 1.6e5 | 2.5e5 | 2.0e6 |
| family size (sampled starts) | 30 | 117 | 343 | 11000 |
| y / height of the family's previous merge | 1.6 | 2.4 | 4.1 | 338 |
| log c1 / log y (larger preimage, larger P) | 0.25 | 0.37 | 0.47 | 0.73 |
| log c2 / log y | 0.46 | 0.56 | 0.64 | 0.81 |
| Kall(y) = number of preimages of y | 13 | 32 | 82 | 563 |
| K1(y) = odd non-leaf preimages | 6 | 11 | 23 | 197 |
| tau(y-1) | 192 | 384 | 768 | 3840 |

**Real vs matched baselines** (means; each merge's own window, then averaged):

| quantity | real | U (uniform y) | W (pairs, K1(K1-1)) | W3 (both depth>=3) | F1 | F3 (flow W3 x W3) |
|---|---|---|---|---|---|---|
| K1(y) | 17.9 | 3.5 | 14.2 | 14.2 | 12.0 | 12.9 |
| K3(y) | 7.6 | 1.2 | 5.0 | 6.2 | 4.7 | 5.8 |
| Kall(y) | 61.7 | 11.1 | 49.0 | 48.9 | 39.8 | 44.8 |
| tau(y-1) | 578 | 157 | 483 | 479 | 410 | 443 |
| Omega(y-1) | 10.0 | 7.8 | 9.7 | 9.8 | 9.2 | 9.5 |
| log c1/log y | 0.361 | 0.270 | 0.347 | 0.349 | 0.339 | 0.347 |
| log c2/log y | 0.542 | 0.457 | 0.538 | 0.539 | 0.533 | 0.535 |
| #preimages of x1 / x2 | 14.3 / 11.2 | 3.9 / 4.0 | 3.5 / 3.5 | 6.0 / 5.9 | 19.3 / 19.9 | 12.4 / 12.4 |
| W3(x1) / W3(x2) (3-step ancestors) | 42.7 / 37.6 | 3.9 / 4.2 | 3.9 / 4.0 | 11.5 / 11.7 | 13.9 / 14.0 | 40.9 / 42.5 |
| x1 prime (c1 = 1) | 0.017 | 0.090 | 0.027 | 0.021 | 0.038 | 0.020 |
| c2 prime | 0.020 | 0.107 | 0.028 | 0.027 | 0.045 | 0.034 |

**Enrichment tests** (`logs/analyze_out.txt`; ~150 feature values: valuations of y-1, tau, Omega, smoothness, Kall/K1/K3, y and x_i mod 12,
c_i prime, Omega(c_i), sizes of c_i and p_i, 3|p_i+1, 5|p_i+1, odd part of gcd(p1+1,p2+1), smoothness of c2 and p2+1, depth, ancestors).
Stop-rule bar: ratio >= 2 (or <= 0.5) and |z| >= 5 with the same sign in both halves:

| definition | U | W | W3 | F1 | **F3** |
|---|---|---|---|---|---|
| D1 (R>=3): values with abs(z)>=3 in A / B; replicated strong | 101/99; 45 | 34/35; 20 | 14/15; 5 | 52/32; 10 | **9/2; 0** |
| D2 (R>=10) | 52/37; 19 | 18/16; 8 | 8/6; 3 | 17/11; 5 | **1/0; 0** |
| OLD(0.9) | 33/29; 14 | 14/10; 7 | 6/5; 2 | 9/10; 3 | **1/1; 0** |

- Every replicated strong deviation against U, W, W3, F1 is one of: many preimages of y (K1, K3, Kall, tau, Omega of y-1, small
  P(y-1) and small-prime-rich c_i and p2+1 go with this), deep or ancestor-rich preimages (depth, W3, #preimages of x_i), or (vs F1)
  x_i = 3 mod 12. All are the size bias of where established orbits are (Q2), and all vanish against F3.
- Largest residual vs F3: K3(y) > 8: A 1.75x (z +4.6), B 1.58x (z +3.6), replicated but below the bar; it is the expected
  finite-depth residual (the true visit density is the infinite-depth flow, F3 stops at 3 levels; the excess shrinks steadily
  U 60x -> W -> W3 -> F1 -> F3 1.6-1.8x). No other value reaches |z| >= 3 in both halves.
- **Measured fact:** relative to flow-weighted random sibling pairs at the same height, established merges show no deviation.
  **Interpretation:** an established merge is a random sibling pair of deep vertices, chosen with the weight two independent
  orbit-like walks give it.

## Q2: what explains the x3 excess (measured facts, then interpretation)
**Mechanism.** Family A is at x and steps to y = T(x). Family B merges into it at y only if B is at a sibling x' != x of x
(T(x') = y). If B's terms are spread over deep vertices with density rho_B, the chance per step is rho_B times the number of deep
siblings of x. The hazard model instead uses P(y in B) = N_B/I (uniform over images, per class mod 60). Since the vertex A visits is
size-biased by its number K of deep preimages, the ratio is

```
            sum_y K(K-1)                         E[K(K-1)]
   M  =  -------------------   (classless:  M = -----------  ,  =1 for Poisson K)
          sum_c S_c^2 / I_c                        E[K]^2

   K   = number of odd preimages of y that have a backward chain of length >= D (deep preimages)
   S_c = sum of K over y in class c (mod 60),  I_c = number of images in class c   (uniform sample of odd y)
```

K is strongly overdispersed: it counts divisors d of y-1 with d-1 prime and P((y-1)/d) <= d-1, and y with highly composite y-1
have dozens (the known old-old vertex 133355324701 has y-1 = 2^2 3^3 5^2 13 19 359 557, tau = 576, 88 preimages, 23 odd non-leaves).

**Predicted M from exact local statistics (no fit; `mtheory.py`, 200k odd y per height, 100k at 1e18; 95% batch-means CI):**

| height | uniform on depth>=1 | depth>=2 | depth>=3 | depth>=4 | flow W_4 | (classless, depth>=3) |
|---|---|---|---|---|---|---|
| 1e10 | 2.34 | 2.37 | 2.35 (2.21-2.50) | 2.30 | 2.05 | 3.40 |
| 1e12 | 2.64 | 2.69 | 2.74 (2.57-2.92) | 2.80 | 2.46 | 3.91 |
| 1e14 | 2.85 | 2.88 | 2.82 (2.68-2.97) | 2.80 | 2.61 | 4.01 |
| 1e16 | 3.16 | 3.22 | 3.22 (3.01-3.43) | 3.23 | 3.22 | 4.53 |
| 1e18 | 3.46 | 3.47 | 3.36 (2.99-3.73) | 3.23 | 2.83 | 4.78 |

**Measured M** (real merges / hazard model, MLE as in `computations/hazard3/fit.py`): 3.05 (95% 1.6-5.2) in hazard3 (1e13-1e17);
this study (`mfit.py`, established part of each run, R >= 3 to end, `logs/mfit_out.txt`): big runs 2.2-3.5 (k8..k13, L12: 3.46,
3.38, 3.02, 2.93, 2.18, 2.93, 3.23), pooled over all runs **M = 3.04** (424 merges, exposure 139.5; runs share trunks, so the pooled
CI is wider than Poisson, roughly 2.4-3.8).

**Model check on real orbit terms** (`orbval.py`, `orb18.py`): the number of deep siblings of the orbit's own predecessor per term
(= merge opportunities per step) agrees with the model: at 1e12, orbit of 1 / of 336798560: D=1 3.44 / 3.62 vs model 3.49, D=3
1.23 / 1.31 vs 1.33; the class mix of orbit terms converges to the model's S_c (total variation 0.13, 0.09, 0.06, 0.04 for D=1..4);
M recomputed with the real orbit class mix: 2.3 (D=1) -> 2.7 (D=4) at 1e12. At 1e13 all 18 families: depth>=3 siblings per term
1.28-1.45 (pooled 1.34, model 1.25), homogeneity chi2 = 15.3 on 17 dof.

**Interpretation.** The x3 is not a hidden attraction between orbits: it is the overdispersion of the number of deep preimages of
a vertex, a purely local, exactly computable statistic. It accounts for roughly 85-100% of the measured factor (theory ~2.7-2.9 at
the heights where M was measured, measured ~3.0-3.2, CIs overlap). It grows slowly with height (about +0.13 per decade, 3.4 at
1e18), which raises the tail estimate for a pair apart at 1e18 only from ~1.6e-4 to ~1.9e-4 and does not affect convergence.
The hazard model can now be made parameter-free by using M(h) from this table instead of a fitted constant.

## Q4: the other agents' merge facts on our data
| claim (LTS notes 1797160, 1766513/14) | our data | status |
|---|---|---|
| old siblings are odd non-leaves | 349/349 established merges | **automatic**: T(x) is odd for every x >= 3 (T(x) - 1 = c(p+1) is even unless x = 2), so every orbit term after step 1 is odd; the preimage on each side is the previous term, which itself has a preimage unless it is a start |
| v2(p+1) = v2(q+1) at old siblings | 349/349; and both equal v2(y-1) | **automatic** given odd preimages: c, c' odd, so v2(p+1) = v2(y-1) = v2(p'+1) |
| P(x) > P(x') for x > x' with T(x) = T(x') | 349/349 | automatic (their Lean-checked collision lemma) |
| non-prime meetings use >= 3 distinct greatest primes (x <= 3e6, clocks <= 6) | 65 merges with both clocks <= 6 among starts ~1e9-1e11 (`feat g`, `logs/q4_paths.txt`): 61 use >= 3; 4 use 2, all with clocks (1,1) (two starts that are siblings), 3 of them with no prime preimage (v = 1378305601, 1787625841, 1813220641) | **false as a general statement** (a direct sibling pair needs only p1 != p2); presumably meant for their k ~ 3k meetings. For established merges it holds trivially (long paths) |
| gcd of the (p+1) along a meeting <= 120 | short meetings: 62/65 hold, the 3 exceptions are clock-(1,1) pairs (gcd 210, 3432, 84180). At the merge vertex itself gcd(p1+1, p2+1) <= 120 in only 20.6% of the 349 established merges (W3 baseline 20.7%) | not a constraint: at one vertex the gcd is >= 2^v2(y-1) and often large; along long paths it is trivially small |
| product transport T(dx) = dT(x) - (d-1) iff P(d) <= P(x) (odd d >= 3) | 86942 cases (2 <= x < 3000, odd 3 <= d < 60), 0 exceptions | **elementary identity**: if P(d) <= P(x) then P(dx) = P(x) and T(dx) = d(T(x)-1)+1; otherwise dx/P(dx) < dx/P(x). Says nothing about merges of established families |
| exact old-old meeting v = 133355324701 (preimages 133347526143, P = 17099; 133160360775, P = 683; rays of 336798560 and 771875000) | reproduced: clocks 85763 / 81364, P values as stated | correct; a typical "hub" vertex (88 preimages) |
| old-old sibling events are 3.0x the offset baseline | our hazard multiplier M ~ 3 (hazard3 and this study) | **agrees, and is explained** (Q2): sibling-count overdispersion |

## Q3: exact candidate conditions and direct tests
**Near-always scan** (`q14.py`): the feature values true at >= 90% of the 349 merges, with their rate in U / W / F3:

| condition | real | U | W | F3 | status |
|---|---|---|---|---|---|
| both preimages depth >= 3, W3(x_i) >= 1 | 1.000 | 0.122 | 0.124 | 1.000 | automatic (orbit terms have long ancestry) |
| both preimages odd, non-leaf; v2(p1+1) = v2(p2+1) = v2(y-1); P(x1) > P(x2) | 349/349 | - | - | - | automatic (Q4) |
| tau(y-1) >= 48 | 0.989 | 0.899 | 0.985 | 0.975 | common in every baseline |
| x1 not prime / c2 not prime | 0.983 / 0.980 | 0.910 / 0.893 | 0.973 / 0.972 | 0.980 / 0.966 | common |
| K1(y) >= 3 | 0.951 | 0.483 | 0.940 | 0.927 | follows from the pair weighting |
| 3 or 5 divides y-1 | 0.940 | 0.810 | 0.940 | 0.900 | follows from the pair weighting |

No condition holds at (nearly) all merges and is rare in the right baseline; the only "always" facts are automatic. **No candidate
exact condition survived**, so per the stop rule no further fishing was done.

**Direct test anyway (the one real effect): does any reference orbit lack merge opportunities?** For every term of an orbit, count the
deep siblings of its own predecessor (vertices where another established orbit could join it). At [1e13, 1.03e13]
(`logs/orb18_out.txt`), depth >= 3 siblings per term: orbit of 1: 1.35 +- 0.10, of 336798560: 1.40 +- 0.10; all 18 families of
`computations/trunks18/starts18.txt` 1.28-1.45 (2 se ~0.1), pooled 1.34, model 1.25; homogeneity chi2 15.3 on 17 dof (D=1..4: 11.8-21.3, 5%
critical 27.6). Every family meets ~1.3 deep merge opportunities per step, the same for all: non-meeting is not explained by a
shortage of siblings on either orbit.

## What would be worth doing next (and what not)
- **Not worth it:** searching for exact local conditions at merge vertices (residues, valuations, smoothness, gcds, factor shapes of
  y-1, c, p+1). Relative to the correct baseline nothing deviates, and the one real effect (merges sit at vertices with many deep
  preimages) is a frequency effect that every orbit meets at the same rate (18-family test). Together with the redirection barrier,
  this closes the "exact arithmetic of how merges happen" route as far as local statistics can see.
- **Cheap and useful:** make the hazard model parameter-free with M(h) from the Q2 table (feat w at more heights up to ~1e19, the
  64-bit limit), redo the B = 1e12 forecast and the tail probability with it. Expected change: small (M 3.4 at 1e18 instead of 3).
- **Possible, low value:** a deeper flow weight (W_5, W_6) for the baseline to remove the last finite-depth residual (K3(y) > 8 is
  1.6-1.8x enriched vs F3, z 3.6-4.6, in both halves; the enrichment shrinks steadily from U -> W -> W3 -> F1 -> F3, as expected if
  the true visit density is the infinite-depth flow).
- A disproof would need a global property of one orbit (e.g. that its terms never have a deep sibling on the other orbit), which
  the data show is a matter of chance at every step (~1.3 deep siblings per term for every family).

## Reproduce
```
cd computations/merges
gcc -O2 -march=native -o mz mz.c -lm
gcc -O2 -march=native -Wno-misleading-indentation -o feat feat.c -lm
python3 brute_check.py                                   # feat preimage counts vs brute force (3000/3000)
./run_mz.sh; ./run_sweep.sh; ./run_sweep2.sh             # merge logs logs/mz_*.txt (sweep2 also writes fm_h*.txt); ~1 h on 6-8 cores
for h in 10 12 14 16; do ./feat w 1e$h 1.2e$h 200000 $h 4 > logs/w_1e$h.txt; done
./feat w 1e18 1.2e18 100000 18 4 > logs/w_1e18.txt
python3 -u mtheory.py logs/w_1e1{0,2,4,6}.txt > logs/mtheory_out.txt; python3 -u mtheory.py logs/w_1e18.txt > logs/mtheory_1e18.txt
./feat o 1 1e12 1.2e12 1 4 > logs/o1_1e12.txt; ./feat o 336798560 1e12 1.2e12 1 4 > logs/oB_1e12.txt
python3 orbval.py logs/o1_1e12.txt logs/w_1e12.txt; python3 orbval.py logs/oB_1e12.txt logs/w_1e12.txt
cp feat feat_o; ./run_orb18.sh; python3 orb18.py > logs/orb18_out.txt   # 18 families at 1e13
for r in L9_s1 L10_s1 L11_s1; do ./feat g 6 < logs/mz_$r.txt; done > logs/q4_paths.txt
./final.sh      # feat m for finished runs, matched baselines (mkbase.py, 4 chunks), analyze.py, q14.py, mfit.py -> logs/*_out.txt
```
