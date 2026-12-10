/-
Copyright (c) 2026 Rao Xiaojia. All rights reserved.
Released under Apache 2.0 license as described in the file LICENSE.
Authors: Rao Xiaojia
-/
import Mathlib.NumberTheory.LucasPrimality

/-!
# Lucas primality certificates (kernel-checked part only)

Ported from Mathlib master `28bb8e1`, `Mathlib/Tactic/Primality/Lucas.lean`, which is not in
Mathlib v4.33.1. Kept: `powMod`, `powMod_def`, `lucasCheck`, `prime_of_lucasCheck`.
Changes for v4.33.1: dropped the `@[csimp]` lemma (needs core's `Nat.powMod`, compiled code only),
the `LucasWitness` helpers and the `meta` tactic section; `ZMod.neg_one_eq_one_iff` (not in v4.33.1)
replaced by `ZMod.neg_one_ne_one`.
-/

namespace Mathlib.Tactic.Primality

/-- A more kernel-efficient version of `b ^ e % m`, computed four bits of `e` at a time by
`Nat.pow`. Replace with `Nat.powMod` once
[lean4#15167](https://github.com/leanprover/lean4/pull/15167) is available. -/
def powMod (b e m : ℕ) : ℕ :=
  if e = 0 then 1 % m else Nat.pow (powMod b (e / 16) m) 16 * Nat.pow b (e % 16) % m

theorem powMod_def (b e m : ℕ) : powMod b e m = b ^ e % m := by
  fun_induction powMod b e m with
  | case1 => simp
  | case2 e _ ih =>
    simp [ih, ← ZMod.natCast_eq_natCast_iff', ← pow_mul, ← pow_add, Nat.div_add_mod']

/-- `lucasCheck p a factorization` checks that `a ^ (p - 1) % p = 1` (via the powMod check for
`q = 2`), that `a ^ ((p - 1) / q) % p ≠ 1` for each `(q, e) ∈ factorization`, and that the
`q ^ e` multiply to `p - 1`. -/
def lucasCheck (p a : ℕ) (factorization : List (ℕ × ℕ)) : Bool :=
  p % 2 == 1 && powMod a ((p - 1) / 2) p == p - 1 &&
    factorization.all (fun f ↦ f.1 == 2 || powMod a ((p - 1) / f.1) p != 1) &&
    (factorization.map fun f ↦ f.1 ^ f.2).prod == p - 1

theorem prime_of_lucasCheck {p a : ℕ} {factorization : List (ℕ × ℕ)}
    (hprime : ∀ f ∈ factorization, f.1.Prime) (h : lucasCheck p a factorization = true) :
    p.Prime := by
  simp only [lucasCheck, Bool.and_eq_true, beq_iff_eq, List.all_eq_true, Bool.or_eq_true,
    bne_iff_ne] at h
  obtain ⟨⟨⟨hodd, hpow2⟩, hpow⟩, hprod⟩ := h
  have hp : 2 < p := by grind [List.prod_eq_zero_iff, pow_eq_zero_iff', Nat.Prime.ne_zero]
  have hneg : (a : ZMod p) ^ ((p - 1) / 2) = -1 := by
    rw [← Nat.cast_pow, ← ZMod.natCast_mod, ← powMod_def, hpow2, Nat.cast_pred (by lia),
      ZMod.natCast_self, zero_sub]
  refine lucas_primality p a ?_ fun q hq hqp h1 ↦ ?_
  · rw [← Nat.mul_div_cancel' (by lia : 2 ∣ p - 1), pow_mul', hneg, neg_one_sq]
  · obtain ⟨_, hx, hqf⟩ := hq.prime.dvd_prod_iff.mp (hprod ▸ hqp)
    obtain ⟨f, hf, rfl⟩ := List.mem_map.mp hx
    obtain rfl := (Nat.prime_dvd_prime_iff_eq hq (hprime f hf)).mp (hq.dvd_of_dvd_pow hqf)
    rcases hpow f hf with h2 | hne
    · have : Fact (2 < p) := ⟨hp⟩
      exact ZMod.neg_one_ne_one (by rwa [h2, hneg] at h1)
    · apply hne
      rw [powMod_def, ← ZMod.val_natCast, Nat.cast_pow, h1, ZMod.val_one'' (by lia)]

end Mathlib.Tactic.Primality
