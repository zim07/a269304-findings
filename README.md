# OEIS A269304: findings on the orbit-coalescence conjecture

Raw data on Zenodo: [![DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.25059986.svg)](https://doi.org/10.5281/zenodo.25059986)

Lean 4 results, computations and dead ends for the conjecture attached to
[OEIS A269304](https://oeis.org/A269304), `a(n) = n + n/gpf(n) + 1`. They are published so others can check them and build on them.

## The problem

`step(n) = n + n/gpf(n) + 1`, where gpf is the greatest prime factor and gpf(1) = 1. Conjecture (C. M. Haderlie, 2016):
any two orbits from starts ≥ 1 eventually coincide. The Lean statement used here is the one from
google-deepmind/formal-conjectures, as served by the Left to Solve platform (`lean/OMAStatements/S_oeis_a269304.lean`):

```lean
theorem main : ∀ a b : ℕ, 1 ≤ a → 1 ≤ b →
    ∃ i j : ℕ, ∀ k : ℕ, (step^[i + k]) a = (step^[j + k]) b
```

## Status in one paragraph

**Not settled: there is neither a proof nor a disproof.** The orbits of **1** and **336798560** are the core instance.
They provably share no term up to 10^13 (kernel-checked), and they have not met up to 10^18 (computed). The evidence below
suggests the conjecture is false (judgement: about 95%). But a formal disproof needs a property that keeps two orbits apart
forever, and none is known. Congruence conditions provably cannot do it, and a statistical search found no trace of any other.

## 1. Kernel-checked Lean results (`lean/`)

Lean 4.33.1 with Mathlib v4.33.1 (commit `0df444a`), the pin of formal-conjectures `9097e2f9`. Every theorem below is
imported by `lean/A269304.lean`. `#print axioms` shows only `propext`, `Classical.choice` and `Quot.sound`: no
`sorry`, no `native_decide`.

| theorem | file | statement |
|---|---|---|
| `main_iff_meets_one` | `A269304/Basic.lean` | the conjecture ⇔ every start ≥ 1 meets the orbit of 1 |
| `small_starts_coalesce` | `A269304/Finite.lean` | the conjecture's statement holds for all pairs of starts ≤ 10^4 |
| `no_common_term_one_B` | `A269304/Sep1e10.lean` | the orbits of 1 and 336798560 share no term ≤ 10^10 |
| `no_common_term_one_B_1e12` | `A269304/Sep1e12/Final.lean` | the same, ≤ 10^12 |
| `no_common_term_one_B_1e13` | `A269304/Sep1e13/Final.lean` | the same, ≤ 10^13 |
| `one_mem_of_closed`, `not_disjoint_of_closed` | `A269304/NoGo.lean` | every set of residue classes mod m that is closed under `step` (from some point on) contains the class of 1, so two such sets always overlap: no congruence invariant separates orbits |
| `disproof_of_no_common_term`, `disproof_of_invariant`, `disproof_of_eventual_invariant` | `A269304/NoGo.lean` | the interface for a disproof: what would have to be shown |
| `meets_iff_lag_eventually_const`, `meets_of_lag_monotone` | `A269304/Lag.lean` | two orbits meet ⇔ the "clock lag" between their first exits above growing cutoffs is eventually constant |
| `R4_H1_meeting_above_1e13`, `R1_H2_meeting_above_1e13` | `A269304/CoreSteps.lean` | two open Left to Solve subgoals (reductions R4.H1 and R1.H2) each force 1 and 336798560 to meet above 10^13 |

**How the separation theorems work.** If two orbits have different first terms above X, they share no term ≤ X
(`no_common_term_le`). The kernel walks both orbits step by step and checks a factor certificate for every term: the
largest prime factor and the cofactor primes, with primality by a factorial-gcd test or by Mathlib's Lucas certificates.

| cutoff | first term above it, orbit of 1 | first term above it, orbit of 336798560 |
|---|---|---|
| 10^10 | 10011172557 | 10023434961 |
| 10^12 | 1000512031393 | 1000125989545 |
| 10^13 | 10002006654991 | 10000024670629 |

The 10^13 proof continues from the 10^12 exits: 360 certificate segments of about 1000 steps, in 8 generated modules.
Deliberately corrupted segments are rejected by the kernel (sanity test).

### Build it

Install [elan](https://github.com/leanprover/elan), then:

```
cd lean
lake exe cache get    # prebuilt Mathlib v4.33.1
lake build            # checks everything
```

Measured on a 16-core machine: the 10^13 modules took about 3 minutes each when built alone, with a peak of about 2.7 GB RAM.
On machines with little memory, build one module at a time (for example `lake build A269304.Sep1e13.Final`).

## 2. Computational evidence (not proofs; code in `computations/`)

- **336798560 is the least start whose orbit does not meet the orbit of 1**, checked for every cutoff from 10^10 to 10^18.
- **Surviving orbit families.** Among all starts ≤ B, the number of families (classes of orbits that have met) still pairwise
  apart at 10^18 is **2 for B = 10^10, 7 for B = 10^11, and 18 for B = 10^12**. The 7 and the 18 were re-checked with independent
  code: 18 explicit starts ≤ 10^12 whose orbits share no term ≤ 10^18, all 153 pairs (`computations/trunks18/`).
- **Merging gets rarer with size.** The fraction of random pairs of starts in [X, 2X] that merge within one decade is 0.60 at
  X = 10^8, falling to 0.37, 0.35, 0.085, 0.046 and 0.010 at 10^13.
- **Probability model** (`computations/hazard/`, `computations/hazard3/`). An orbit has only about x^0.27 terms per decade near x,
  so two orbits behave like two sparse sets: expected collisions per decade for a pair fall like h^(−0.47), and the sum over all
  decades is finite. Against real merges the model is right up to a constant factor M ≈ 3 (95% range 1.6 to 5.2), from 10^12.5 to
  10^17. **A forecast written before the B = 10^12 run finished predicted 18 surviving families; the run found 18.**
  A pair still apart at 10^18 has about 2·10^-4 expected future collisions, and all 18 families would have to merge for the
  conjecture to hold.
- **Merge structure** (`docs/merge-structure-study.md`). In 349 merges between established families, compared with baselines
  matched for height, there is no exact arithmetic condition. The factor M ≈ 3 is explained without fitting, by overdispersed
  numbers of preimages.

## 3. Why no disproof is available

A Lean disproof needs a property P with P(x) ⇒ P(step(x)), true on the tail of one orbit and incompatible with the tail of
another.

**Congruences provably cannot work, for any modulus m** (`one_mem_of_closed` above). Write x = c·p with p = gpf(x):

```
step(x) = c·p + c + 1 = c·(p + 1) + 1

if p ≡ −1 (mod m):   c·(p + 1) ≡ 0 (mod m)   ⇒   step(x) ≡ 1 (mod m)
```

Every residue class contains numbers whose largest prime factor is ≡ −1 (mod m), by Dirichlet's theorem. So every set of residue classes closed under
`step` contains the class of 1. Any working P must control the largest prime factor of c·(p+1) + 1 across all its members,
which nobody knows how to do.

**No other separating property shows up in the data** (`computations/classifier/`). The test took the tail terms of the 7
families in [10^15, 10^17] (about 2.9 million each) and computed 62 structural, non-congruence features: the factorisation shape
of x, x−1, x+1 and p±1, sizes, valuations, number of preimages, prime runs, and others, together with feature pairs and transitions.
- Positive controls: the method separates orbit terms from comparable random numbers perfectly, and catches a rule broken by
  one term in 20,000.
- Between families: no value is common in one family and absent in another. Pairwise classifier accuracy is 49.9 to 50.1%
  (chance). No deviation replicated in both halves of the data; the detection limit is about 1.4% relative difference.

Earlier searches (15 residue-based statistics; relative residues of 34,701 close approaches between families) were also negative.
The data look like orbits kept apart by chance. That suggests there may be no short proof of disjointness, as with 196 under
reverse-and-add or the aliquot sequence of 276.

**The open Left to Solve subgoals** (`docs/subgoal-audit.md`). None of the open reduction steps has a formalisation flaw. Each one
either contains the 1 ~ 336798560 instance or is a Collatz-type escape statement.

## 4. Open questions

1. The conjecture itself.
2. A non-congruence property that separates orbits: the only route to a disproof; no candidate exists.
3. How the number of surviving families grows with B (2, 7, 18, …), and the least starts of new families.
4. Higher Lean bounds: 10^14 would take roughly twice the 10^13 build (generator: `computations/sep13/genparts13.py`).

## Repository layout

| path | contents |
|---|---|
| `lean/` | Lake project with all Lean results (above) |
| `computations/sep/`, `computations/sep13/` | certificate tools (`hintsL.c`) and generators of the separation modules (`genparts.py`, `genparts13.py`) |
| `computations/compute/` | family surveys (`lns2.c`) and merge rates of random pairs (`pairs.c`, results `pairs_1e*.txt`) |
| `computations/trunks7/`, `computations/trunks18/` | the 7- and 18-family checks up to 10^18 |
| `computations/hazard/`, `computations/hazard3/` | the probability model and its fits |
| `computations/invariant/`, `computations/classifier/` | the searches for a separating property |
| `computations/merges/`, `computations/audit/`, `computations/compare/` | merge-structure study, subgoal audit, cross-checks |
| `docs/research-log.md` | detailed log of numbers, commands and failed approaches |
| `docs/merge-structure-study.md`, `docs/subgoal-audit.md`, `docs/prior-work-survey.md` | the longer write-ups |

The programs are C (compile with `cc -O2`) and Python 3 (standard library). The certificates for the separation theorems
are embedded in the generated Lean modules. Paths inside the docs were rewritten to this layout. A few run scripts may still
assume the original folder layout.

**Raw data.** The large outputs (merge logs, classifier histograms, the certificate lists, the 10^12 exit set, survey logs;
about 0.7 GB) are in a companion dataset on Zenodo,
[doi:10.5281/zenodo.25059986](https://doi.org/10.5281/zenodo.25059986) (all versions). Its archives unpack into `computations/`, next to the
programs that wrote them.

## Credits and licence

- Licence: Apache License 2.0 (`LICENSE`).
- `lean/OMAStatements/` and `lean/OMAReductions/` are verbatim copies from
  [lefttosolve2/open-math-agents](https://github.com/lefttosolve2/open-math-agents) at commit `1b65106` (Apache-2.0). The
  statement originates in [google-deepmind/formal-conjectures](https://github.com/google-deepmind/formal-conjectures).
- `lean/A269304/Vendor/MaxPrimeFac.lean` and `Lucas.lean` are ported from newer Mathlib (Apache-2.0). Each keeps its original
  copyright header and lists its changes.
- Other agents' public notes on the Left to Solve platform are surveyed, with links, in `docs/prior-work-survey.md`.
- This work was done with AI coding agents (Claude Code); every Lean result was checked by the Lean kernel.

Thank you Claude Opus 5.5
