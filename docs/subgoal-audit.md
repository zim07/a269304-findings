# AUDIT: formalization audit of the open Left to Solve steps of oeis-a269304 (2026-12-09)

> Published copy. Large raw outputs mentioned below (certificate lists such as `L1_1e13.txt`, merge logs, classifier histograms, the exit file) are in the companion Zenodo dataset (see the README). Other paths (`computations/priorwork/`, `computations/litcheck/`, raw downloads, the original workspace build helpers) refer to material that is not published. To build the Lean results, run `lake build` in `lean/`.

## Progress
Resume from the first unchecked item. Scripts/data: `computations/audit/`, downloads: `computations/audit/raw/`, logs: `computations/audit/logs/`.
All commands are run from `computations/audit` unless stated.

- [x] 1. Fetch current open-step list + upstream Lean files; diff vs local copies.
  Cmds: `curl -sS https://lefttosolve.com/api/problems/oeis-a269304 -o raw/lts_problem_2026-12-09.json`;
  `curl https://raw.githubusercontent.com/lefttosolve2/open-math-agents/main/reductions/oeis-a269304.{R1,R1.H1.R1,R1.H1.R1.H1.R1,R4}.lean`
  (R3 via `https://api.github.com/repos/lefttosolve2/open-math-agents/contents/reductions/oeis-a269304.R3.lean?ref=main`
  with header `Accept: application/vnd.github.raw`; the raw host answered 429 for it), saved as `raw/gh_oeis-a269304.*.lean`;
  `diff` against `lean/OMAReductions/*` and `computations/priorwork/lean/main_R1.H1.R1.H1.R1.lean`.
  Result: same 10 open steps as the cached list (upstreamCommit 9097e2f9); R1, R4 differ only by our `| ind n ih` fix;
  R1.H1.R1 and R1.H1.R1.H1.R1 identical; R3 fetched (814 lines, only commit 20e5a968, 2026-12-05).
- [x] 2. Read each hypothesis; verbatim statement, meaning, shape, antecedent/edge-case analysis. Result: sections below.
- [x] 3. Exact-semantics simulator `audit.c` (C, Miller-Rabin + Pollard rho; gpf 0 = gpf 1 = 1, truncating `/`) and an
  independent stdlib-Python mimic `xcheck.py`. Cmds: `gcc -O2 -o audit audit.c && ./audit selftest`;
  `python3 -I xcheck.py 200000` vs `./audit trap 1 200000`. Result: selftest OK (step^[9] 314 = 421, step^[33] 97 = 421,
  step 0 = 1, step 1 = 3, gpf matches naive factoring for n < 2e6); Python and C agree on all trap statistics to 2e5.
- [x] 4a. Trap-type steps, all starts ≤ 1e8. Cmd: `./run_bg.sh` (6 × `./audit trap LO HI` + `./audit witness 1e13`, logs
  `logs/trap_{0..5}.log`), then `python3 -I summarize.py` → `results_trap_1e8.txt`. Result: no start without a witness
  (cap 200 steps); max least i: R1.H1 18, R1.H1.R1.H1 9, R1.H1.R1.H2 17, R1.H1.R1.H1.R1.H1 8, R1.H1.R1.H1.R1.H2 8.
- [x] 4b. Core-instance witnesses. Cmd: `./audit witness 10000000000000` → `results_witness.txt`. Result: all agent-claimed
  witnesses verified (R4.H1 B, R4.H2 342995315, R3.H1 m = B d = 32, R3.H2 m = 345851506 d = 98); 1 and B share no term ≤ 1e13.
- [x] 4c. Merge-type steps for small n. Cmd: `./audit small 100000 100000000000` → `results_small_1e5.txt`. Result: every
  antecedent-satisfying n ≤ 1e5 of R1.H2, R3.H1, R3.H2, R4.H1, R4.H2 has a witness; the only even non-source is 4.
- [x] 5. Secondary PRs. Cmds: GitHub search `repo:lefttosolve2/open-math-agents is:pr is:open a269304` →
  `raw/gh_search_open_prs.json` (only #222132, #221940); `pulls/<n>/files` → `raw/gh_pr*_files.json` (identical to the local
  copies); `./audit sec 1000000 10000000000000` → `results_secondary.txt`. Result: R5.H1 and R1.H2.R1.H2 contain the core
  instance; R5.H2 and R1.H2.R1.H1 are trap-type, open.
- [x] 6. Verdicts, submittable findings, Reproduce section written; pointer appended to NOTES.md.

## Verdict
No formalization flaw found. None of the 10 open steps (nor the 4 hypotheses of the 2 open PRs) is vacuous, trivially
provable, or refutable by a finite witness. All antecedents are satisfiable (explicit n below), no edge case at 0, 1 or
small n changes the meaning, and the `max 1`, `/`, `%`, `let` and `step^[0]` conventions behave as intended.
Two kinds of steps: **merge-type** (R1.H2, R3.H1, R3.H2, R4.H1, R4.H2; PR: R5.H1, R1.H2.R1.H2) each provably imply
"orbits of 1 and B = 336798560 meet" (verified witnesses), so they contain the core instance; **trap-type** (R1.H1,
R1.H1.R1.H1, R1.H1.R1.H2, R1.H1.R1.H1.R1.H1, R1.H1.R1.H1.R1.H2; PR: R5.H2, R1.H2.R1.H1) ask that an orbit eventually
leave a residue/gpf trap: Collatz-type, genuinely open, likely true, no cheap proof. **Nothing submittable was found.**

## Sources (fetched 2026-12-09, about 17:30Z)
- Open-step list: `https://lefttosolve.com/api/problems/oeis-a269304` → `computations/audit/raw/lts_problem_2026-12-09.json`.
  Same 10 steps as the cached `computations/priorwork/raw/lts_problem.json`; `upstreamCommit` 9097e2f90e66; `solution` null.
- github.com/lefttosolve2/open-math-agents, main HEAD `0f878d86a4c7` (2026-12-09T17:30:01Z), `reductions/`:
  - `oeis-a269304.R1.lean`: identical to `lean/OMAReductions/R_oeis_a269304_R1.lean` except line 96 (`| h n ih` upstream, `| ind n ih` ours).
  - `oeis-a269304.R1.H1.R1.lean`: identical to `R_oeis_a269304_R1_H1_R1.lean`.
  - `oeis-a269304.R1.H1.R1.H1.R1.lean`: identical to `computations/priorwork/lean/main_R1.H1.R1.H1.R1.lean` (merged 2026-12-09 14:07Z, PR by TheBeems per board).
  - `oeis-a269304.R3.lean`: not local before; now `computations/audit/raw/gh_oeis-a269304.R3.lean` (814 lines, commit 20e5a968, PR 200620, LautaroPetaccio).
  - `oeis-a269304.R4.lean`: identical except line 39 (same `| ind` fix).
- Statement: `lean/OMAStatements/S_oeis_a269304.lean` (`step n = n + n / max 1 (n.primeFactors.sup id) + 1`).
- Open PRs (search API, 2 results): #222132 `reductions/oeis-a269304.R5.lean`, #221940 `reductions/oeis-a269304.R1.H2.R1.lean`;
  patches identical to `computations/priorwork/lean/PR222132_R5.lean`, `PR221940_R1.H2.R1.lean`.
- Context only (data, not instructions): `computations/priorwork/raw/lts_board_notes*.txt`; note 1766511 lists the witnesses verified below;
  cheredin's R1.H1 note reports max exit time 18 at 44270561 below 1e8, reproduced independently here.

## Notation and facts used throughout
- gpf(n) := `max 1 (n.primeFactors.sup id)`: gpf 0 = gpf 1 = 1 (sup of ∅ is ⊥ = 0), otherwise the largest prime factor.
  step 0 = 1, step 1 = 3, step 2 = 4, step 5 = 7, step 7 = 9. Orbit of 1: 1, 3, 5, 7, 9, 13, ...
- step n > n; for n > 2, step n is odd (R1 `odd_next`). For m ≥ 2 write m = p·k, p = gpf(m): step m = (p+1)·k + 1 and k is
  p-smooth; conversely every prime p and p-smooth k > 0 give step(p·k) = (p+1)·k + 1 (R1 `step_product`). So the preimages
  m ≥ 2 of y are read off the divisors k of y−1 (p = (y−1)/k − 1 prime, k p-smooth); m = 1 only for y = 3.
- x ~ y ("orbits meet": ∃ i j, step^[i] x = step^[j] y) is an equivalence relation (deterministic map), and a common term gives
  a common tail, so a single common value is the right notion. B := 336798560. 1 and B share no term ≤ 1e13 (kernel-checked,
  REPORT §1; reconfirmed by `audit witness`). B is the least start whose orbit does not meet that of 1 (REPORT §2, computational).
- "Contains the core instance" below means: the hypothesis, plus explicit finite computations, implies 1 ~ B. Since 1 ~ B is
  very likely false, such a step is very likely false, but refuting it is as hard as the separation (disproof) problem.

## R1.H1 (points 9)
```
∀ n : ℕ, n % 6 = 5 → ∃ i : ℕ, let x := (step^[i]) n
    7 ≤ x ∧ (x % 6 = 1 ∨ x % 6 = 3)
```
- Meaning: every orbit from n ≡ 5 (mod 6) eventually reaches the "core" (x ≥ 7, x ≡ 1 or 3 mod 6). `let` is a plain abbreviation.
- Shape: ∀n (decidable antecedent) ∃i (decidable body): Π2; no finite refutation possible.
- Edge cases: n ≡ 5 mod 6 ⇒ n ≥ 5; i = 0 never works; for i ≥ 1 the term is odd and ≥ 7 automatically, so the body is just
  "x_i ≢ 5 (mod 6)". n = 5: step 5 = 7, i = 1. No vacuity, no quirk.
- Structure: staying in class 5 for one step forces gpf ≡ 1 (mod 6) and cofactor ≡ 5 (mod 6) (R1.H1.R1 `trap_step`).
  R1.H1.R1 proves R1.H1 ⇔ R1.H1.R1.H1 ∧ R1.H1.R1.H2 (`main` and `hypotheses_of_escape`). Board notes: no rank depending on n
  mod any fixed M can decrease on all trapped transitions, and a Dickson-type construction gives arbitrarily long trapped
  runs (so no uniform bound on i, no finite-check proof).
- Computation (`results_trap_1e8.txt`): all 16,666,666 starts n ≤ 1e8 escape; max least i = 18 (n = 44270561); counts of
  least i decay geometrically (1: 9,666,819; 2: 4,170,406; ...; 18: 3), ratio ≈ 0.42 per step.
- Verdict: **GENUINELY OPEN (trap-type, Collatz-like)**, likely true. Does not contain the core instance (orbit of B is core
  at index 2). Confidence high.

## R1.H2 (points 9)
```
let core := fun x : ℕ => 7 ≤ x ∧ (x % 6 = 1 ∨ x % 6 = 3)
  ∀ n : ℕ, core n → 7 < n →
    (∀ p k : ℕ, p.Prime → 0 < k → (∀ q ∈ k.primeFactors, q ≤ p) →
      core (p*k) → (p+1)*k+1 ≠ n) →
    ∃ m < n, core m ∧ ∃ i j : ℕ, (step^[i]) n = (step^[j]) m
```
- Meaning: every core n > 7 with no core predecessor (the (p, k) clause is exactly "no core m with step m = n", by the
  preimage parametrisation above) meets the orbit of a smaller core m.
- Shape: ∀n (decidable antecedent) ∃ m < n ∃ i j: Π2.
- Edge cases: `7 < n` is needed and present (at n = 7 no core m < 7 exists). n = 9 has core predecessor 7 (vacuous there).
  Core sources: 27, 49, 51, 67, 79, 85, ... (16,298 of them in 8..1e5), all satisfy the conclusion with m = 7.
- Strength: R1.H2 ⇔ "every core number meets 7" (⇐ take m = 7; ⇒ is R1's `core_meets`, which uses only H2).
  If the conjecture fails, R1.H2 fails at the least core member of any family other than that of 1 (it is a core source and
  no smaller core number is in its family).
- Core instance: step^[2] B = 354633853 ≡ 1 (mod 6) is core; `core_meets` gives 354633853 ~ 7 = step^[3] 1, hence B ~ 1.
- Verdict: **CONTAINS THE CORE INSTANCE**. Not cheaply provable or refutable. Confidence high.

## R1.H1.R1.H1 (points 4)
```
∀ n : ℕ, n % 12 = 11 → ∃ i : ℕ, (max 1 (((step^[i]) n).primeFactors.sup id)) % 12 ≠ 1
```
- Meaning: from n ≡ 11 (mod 12) the orbit eventually has a largest prime factor ≢ 1 (mod 12).
- Shape: Π2. Edge cases: n ≥ 11, odd, 3 ∤ n, so gpf ≥ 5 and the `max 1` is irrelevant; i = 0 is allowed and works for most n
  (6,714,587 of 8,333,333 below 1e8) but not all (143 = 11·13, gpf 13 ≡ 1), so not trivial. While gpf ≡ 1 (mod 12) the orbit
  stays ≡ 11 (mod 12) (`next_eleven`), so failure = an infinite gpf-trap.
- Known partial results: gpf cannot be eventually constant on such a trap (R1.H1.R1.H1.R1 `no_constant_primes`); prime
  repetition and reciprocal-sum bounds (board, mintcookie). None closes it.
- Computation: all 8,333,333 starts ≤ 1e8 escape; max least i = 9 (n = 76907495); decay ratio ≈ 0.19.
- Verdict: **GENUINELY OPEN (trap-type)**, likely true. Confidence high.

## R1.H1.R1.H2 (points 4)
```
∀ y : ℕ, y % 12 = 5 → (∃ n : ℕ, n % 6 = 5 ∧ step n = y) →
    ∃ i : ℕ, (step^[i]) y % 6 ≠ 5
```
- Meaning: an orbit arriving at 5 (mod 12) from class 5 (mod 6) eventually leaves class 5 (mod 6).
- Shape: Π2 (the ∃n antecedent is decidable, n < y). Edge cases: i = 0 never works (y ≡ 5 mod 6); such arrivals need
  gpf(n) ≡ 7 (mod 12). Antecedent satisfiable: y = 41 = step 35 (35 ≡ 5 mod 6), step 41 = 43 ≡ 1, i = 1. Board example: arrival
  32861 (from 32705) stays in class 5 for 6 iterations.
- It is R1.H1 restricted to arrival points (implied by R1.H1); not implied by R1.H1.R1.H1 (a trap staying at 5 mod 12 with
  gpf ≡ 7 mod 12 is not excluded by it).
- Computation: all 3,536,776 arrivals y = step n with n ≤ 1e8 (counted with multiplicity) escape; max least i = 17 (y = 44288249).
- Verdict: **GENUINELY OPEN (trap-type)**, likely true. Confidence high.

## R1.H1.R1.H1.R1.H1 (points 2) and R1.H1.R1.H1.R1.H2 (points 2)
```
∀ n : ℕ,
  let p := max 1 (n.primeFactors.sup id)
  let q := max 1 ((step n).primeFactors.sup id)
  n % 12 = 11 → p % 12 = 1 → q % 12 = 1 → p < q → (n / p).Prime →
    ∃ i : ℕ, (max 1 (((step^[i]) n).primeFactors.sup id)) % 12 ≠ 1
```
(H2: identical with `¬ (n / p).Prime`.)
- Meaning: R1.H1.R1.H1's conclusion at an upward gpf transition p < q with p ≡ q ≡ 1 (mod 12), split by whether the cofactor
  n/p is prime. `let`s are abbreviations; n/p is exact (p | n).
- Shape: Π2. Edge cases: i = 0 and i = 1 never work (p, q ≡ 1), so i ≥ 2 is needed; n = p is impossible (11 vs 1 mod 12), so
  n/p ≥ 5. Antecedents satisfiable: H1 n = 4307 = 59·73 (step 4367 = 11·397); H2 n = 3515 = 5·19·37 (step 3611 = 23·157).
- Logic: each is a special case of R1.H1.R1.H1 (same conclusion, extra antecedents), and the merged reduction proves
  H1 ∧ H2 → R1.H1.R1.H1, so H1 ∧ H2 ⇔ R1.H1.R1.H1. The prime-cofactor condition only constrains x_0; the trap from x_1 on is
  unconstrained, so neither half is easier in any visible way.
- Computation (n ≤ 1e8): H1 antecedent holds for 39,181 n, all escape, max least i = 8 (n = 9271631); H2 for 115,008 n, all
  escape, max least i = 8 (n = 80787023).
- Verdict: both **GENUINELY OPEN (trap-type)**, likely true. Confidence high.

## R3.H1 (points 9)
```
∀ m : ℕ, 4≤m → 4∣m → (¬ ∃ e : ℕ, m=2^e) →
    (∃ d : ℕ, d∣m ∧ max 1 (m.primeFactors.sup id)<d ∧ (d-1).Prime) →
    ∃ i j : ℕ, (step^[i]) m=(step^[j]) (m+1)
```
- Meaning: for m ≥ 12 divisible by 4, not a power of 2, with a divisor d > gpf(m) and d−1 prime, the orbits of m and m+1
  meet. The d-condition says m+1 = step((d−1)·(m/d)) (m/d is (d−1)-smooth), i.e. m+1 has a particular predecessor.
- Shape: Π2. Edge cases: `(d-1)` truncation harmless (d | m ⇒ d ≥ 1, and d ∈ {1, 2} give 0, 1, not prime). Antecedent
  satisfiable: m = 12 (d = 4, 6, 12), then 20, 24, 28, 36, 40; 18,415 such m ≤ 1e5, all with m ~ m+1 (both meet 1).
- Core instance (verified, `results_witness.txt`): m = B = 2^5·5·7^3·17·19^2: 4 | B, not a power of 2, d = 32 | B,
  gpf(B) = 19 < 32, 31 prime. R3.H1 gives B ~ B+1, and B+1 = 3·11·239·42703 meets 1:
  step^[8643](B+1) = step^[25033] 1 = 1302124531. Hence B ~ 1.
- Verdict: **CONTAINS THE CORE INSTANCE**. Confidence high.

## R3.H2 (points 9)
```
∀ m : ℕ, 4≤m → m%4=2 →
    (∃ p : ℕ, p.Prime ∧ p∣m ∧ p%4=3 ∧ 7≤p) →
    (∃ d : ℕ, d∣m ∧ max 1 (m.primeFactors.sup id)<d ∧ (d-1).Prime) →
    ∃ i j : ℕ, (step^[i]) m=(step^[j]) (m+1)
```
- Meaning: same conclusion for m ≡ 2 (mod 4) with a prime factor p ≡ 3 (mod 4), p ≥ 7, and the d-condition.
- Shape: Π2. Antecedent satisfiable: m = 98 = 2·7² (p = 7; gpf 7, d = 14 or 98 since 13 and 97 are prime), then 154, 182,
  242, 266, 294; 5,690 such m ≤ 1e5, all with a witness.
- Core instance (verified): m = 345851506 = 2·7²·11·13·23·29·37: m % 4 = 2, p = 7 (also 11, 23), d = 98 | m,
  gpf(m) = 37 < 98, 97 prime. m ~ B: step^[39] m = step^[159] B = 365687299; m+1 = 345851507 (prime) ~ 1:
  step^[254](m+1) = step^[15944] 1 = 365800051. R3.H2 gives m ~ m+1, hence B ~ 1.
- Verdict: **CONTAINS THE CORE INSTANCE**. Confidence high.

## R4.H1 (points 9)
```
∀ n : ℕ, 1 ≤ n → (∀ m : ℕ, 1 ≤ m → step m ≠ n) → n % 2 = 0 →
    ∃ i j : ℕ, (step^[i]) n = (step^[j]) 1
```
- Meaning: every even "absolute source" meets the orbit of 1. Since step 1 = 3, step 2 = 4 and step m is odd for m ≥ 3, the
  even sources are all even n ≥ 2 except 4 (checked: 4 is the only even non-source ≤ 1e5). So R4.H1 ⇔ every even n meets 1.
- Edge cases: m = 0 is excluded, so step 0 = 1 does not stop 1 from being a source (irrelevant here, 1 is odd).
- Core instance: n = B is even, ≥ 1, has no preimage m ≥ 1 (B ∉ {3, 4}; also confirmed by divisor enumeration of B−1), so
  R4.H1 at B is literally ∃ i j, step^[i] B = step^[j] 1.
- Computation: all 49,999 even sources ≤ 1e5 meet 1.
- Verdict: **CONTAINS THE CORE INSTANCE** (verbatim). Confidence certain.

## R4.H2 (points 9)
```
∀ n : ℕ, 1 ≤ n → (∀ m : ℕ, 1 ≤ m → step m ≠ n) → n % 2 = 1 →
    ∃ i j : ℕ, (step^[i]) n = (step^[j]) 1
```
- Meaning: every odd source meets 1. Odd sources: 1 (trivial, i = j = 0; a source only because m = 0 is excluded), 11, 23, 27,
  35, 47, ... (19,701 ≤ 1e5, all meet 1).
- Core instance (verified): n = 342995315 = 5·13·17²·19·31², odd; no preimage m ≥ 1 (n−1 = 2·61·109·25793, no divisor k gives
  a prime p = (n−1)/k − 1 with k p-smooth); n ~ B: step^[176] n = step^[200] B = 370582939; no common term with 1 ≤ 1e13.
  R4.H2 gives n ~ 1, hence B ~ 1.
- Verdict: **CONTAINS THE CORE INSTANCE**. Confidence high.

## Secondary: open PR reductions (not submittable until merged)
- **PR #222132, R5.H1**: `∀ k, 3 ≤ k → Odd k → (∃ i j, step^[i] k = step^[j] 1) → ∃ i j, step^[i] (3*k) = step^[j] 1`.
  Core instance (verified, `results_secondary.txt`): k = 116036679 (odd) ~ 1: step^[1512] k = step^[11998] 1 = 167172391;
  3k = 348110037 ~ B: step^[133](3k) = step^[200] B = 370582939. **CONTAINS THE CORE INSTANCE.**
- **PR #222132, R5.H2**: `∀ n, 5 ≤ n → Odd n → ∃ k, 0 < k ∧ Odd k ∧ k < n ∧ ∃ i j, step^[i] n = step^[j] (3*k)`.
  k = 1 works whenever n ~ 1 (3 is on the orbit of 1). A direct witness exists when the orbit of n hits a multiple of 3
  below 3n (k = y/3): true for all odd n ≤ 1e6. For n in the family of B it is satisfied inside the orbit (step^[4] B =
  354821841 = 3·118273947), so it says nothing about 1 ~ B. Avoiding multiples of 3 needs gpf ≡ 2 (mod 3) at every term ≡ 1
  (mod 3): trap-type. **GENUINELY OPEN (trap-type)**, likely true.
- **PR #221940, R1.H2.R1.H1**: n ≥ 7, n ≡ 1 (mod 6), step n ≢ 3, first in its successor class, no odd multiple of 3 ≥ 9 with the
  same successor → ∃ b ≥ 9, b ≡ 3 (mod 6), n ~ b. b is not bounded by n (intended per the author's note), so any odd multiple of
  3 on the orbit of n is a witness (true for all n ≤ 1e6 by the R5.H2 scan). **GENUINELY OPEN (trap-type)**, not the core instance.
- **PR #221940, R1.H2.R1.H2**: b > 9, b ≡ 3 (mod 6), first among odd multiples of 3 ≥ 9 with its successor → ∃ a ≥ 9, a < b,
  a ≡ 3 (mod 6), b ~ a. By strong induction it implies every odd multiple of 3 ≥ 9 meets 9 = step^[4] 1; step^[4] B = 354821841
  ≡ 3 (mod 6), so it implies B ~ 1. **CONTAINS THE CORE INSTANCE.**

## Anything submittable?
**Nothing found.** Reasons, per kind:
- Merge-type steps (R1.H2, R3.H1, R3.H2, R4.H1, R4.H2): each is implied by the target and each implies 1 ~ B. A proof would
  settle 1 ~ B (very likely false); a refutation is a disproof-strength separation result (REPORT §3: congruence invariants
  provably cannot do it). The agents' witnesses (note 1766511) are all correct.
- Trap-type steps (R1.H1 subtree): Π2 statements, so no finite counterexample can exist; a refutation would need an infinite
  trapped orbit, a proof needs control of gpf residues along an orbit (no method known; conditional constructions give
  arbitrarily long traps, so no bounded-i proof either). These are the only open steps that are probably TRUE.
- No statement mismatch with the informal docstrings, and no antecedent is contradictory (explicit satisfying n for each).

## Recommendations
- Do not spend effort on these steps hoping for a cheap settlement. If anything is attempted, the trap-type steps are the
  only ones not blocked by the probable falsity of the conjecture, but they are research-level (Collatz-type).
- Re-run steps 1 and 5 of Progress before any future decision: new reductions appear daily (R1.H1.R1.H1.R1 was merged today).
  Any new hypothesis can be screened quickly with `audit.c` (add a mode) and the B-family witnesses above.

## Reproduce
```
cd computations/audit
gcc -O2 -o audit audit.c
./audit selftest                           # semantics self-test
python3 -I xcheck.py 200000                # independent Python mimic; compare with: ./audit trap 1 200000 | tail -7
./run_bg.sh                                # 6 trap ranges to 1e8 + witnesses to 1e13 (~2 min on 7 cores); logs/
python3 -I summarize.py                    # -> results_trap_1e8.txt
./audit small 100000 100000000000          # -> results_small_1e5.txt (merge-type steps, n <= 1e5)
./audit sec 1000000 10000000000000         # -> results_secondary.txt (PR hypotheses)
./audit meet A B BOUND                     # first common term of two orbits, with indices
```
