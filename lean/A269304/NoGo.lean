import OMAStatements.S_oeis_a269304
import Mathlib.NumberTheory.LSeries.PrimesInAP

/-!
# Congruence no-go theorem and disproof interface (session 5, 2026-12-10)

Self-contained: imports only the official statement and Mathlib (no `Vendor` files), and follows the
Left to Solve checker rules (no double quotes, no forbidden tokens), so it can be pasted into a note.

* `exists_step_eq_one_mod`: every residue class mod `m` contains arbitrarily large `x` with
  `step x ≡ 1 (mod m)` (Dirichlet's theorem, `Nat.forall_exists_prime_gt_and_eq_mod`).
* `one_mem_of_closed`, `not_disjoint_of_closed`: every nonempty residue set mod `m` closed under `step`
  (for large arguments) contains the class of `1`; two such sets always meet. So no congruence invariant,
  for any modulus, can separate two orbits (a kernel-checked form of the known dead end).
* `disproof_of_no_common_term`, `disproof_of_invariant`, `disproof_of_eventual_invariant`: the shapes a
  refutation `¬ (type_of% @OMA.S_oeis_a269304.main)` can take.
-/

namespace OMA.A269304.NoGo

open OMA.S_oeis_a269304

/-- The inline greatest prime factor of `p * k` is `p` when `p` is prime and every prime factor
of `k ≥ 1` is at most `p`. -/
theorem gpf_prime_mul {p k : ℕ} (hp : p.Prime) (hk : 0 < k)
    (hks : ∀ q ∈ k.primeFactors, q ≤ p) :
    max 1 ((p * k).primeFactors.sup id) = p := by
  rw [Nat.primeFactors_mul hp.ne_zero hk.ne', hp.primeFactors, Finset.sup_union,
    Finset.sup_singleton]
  have h1 : k.primeFactors.sup id ≤ p := Finset.sup_le fun q hq => hks q hq
  have h2 : 1 ≤ p := hp.one_lt.le
  simp only [id]
  omega

/-- `step (p * k) = (p + 1) * k + 1` for a prime `p` and a `p`-smooth `k ≥ 1`. -/
theorem step_prime_mul {p k : ℕ} (hp : p.Prime) (hk : 0 < k)
    (hks : ∀ q ∈ k.primeFactors, q ≤ p) :
    step (p * k) = (p + 1) * k + 1 := by
  unfold step
  rw [gpf_prime_mul hp hk hks, Nat.mul_div_cancel_left _ hp.pos]
  ring

/-- Core lemma: in every residue class `r` modulo `m` there are arbitrarily large `x` with
`step x ≡ 1 (mod m)`. Take `x = p * c` with `c ≡ -r`, `1 ≤ c < p` and a prime `p ≡ -1 (mod m)`
(Dirichlet); then `step x = (p + 1) * c + 1 ≡ 1`. -/
theorem exists_step_eq_one_mod (m : ℕ) [NeZero m] (r : ZMod m) (N : ℕ) :
    ∃ x > N, (x : ZMod m) = r ∧ (step x : ZMod m) = 1 := by
  set c : ℕ := (-r).val + m with hc
  have hm : 0 < m := Nat.pos_of_ne_zero (NeZero.ne m)
  have hcpos : 0 < c := by omega
  have hclt : c < 2 * m := by have := ZMod.val_lt (-r); omega
  obtain ⟨p, hpN, hp, hpm⟩ :=
    Nat.forall_exists_prime_gt_and_eq_mod (q := m) (a := -1) isUnit_one.neg (N + 2 * m)
  have hcp : c < p := by omega
  have hks : ∀ q ∈ c.primeFactors, q ≤ p := fun q hq =>
    (Nat.le_of_mem_primeFactors hq).trans hcp.le
  have hcr : (c : ZMod m) = -r := by
    rw [hc]; push_cast; rw [ZMod.natCast_val, ZMod.cast_id', id, ZMod.natCast_self, add_zero]
  refine ⟨p * c, ?_, ?_, ?_⟩
  · have : p ≤ p * c := Nat.le_mul_of_pos_right p hcpos
    omega
  · push_cast; rw [hpm, hcr]; ring
  · rw [step_prime_mul hp hcpos hks]; push_cast; rw [hpm, hcr]; ring

/-- **Congruence no-go theorem.** For every modulus `m ≥ 1` and threshold `N`, every nonempty set of
residues mod `m` that is closed under `step` for arguments `≥ N` contains the class of `1`. -/
theorem one_mem_of_closed (m : ℕ) [NeZero m] (N : ℕ) (S : Set (ZMod m)) (hS : S.Nonempty)
    (hclosed : ∀ x ≥ N, (x : ZMod m) ∈ S → (step x : ZMod m) ∈ S) : (1 : ZMod m) ∈ S := by
  obtain ⟨r, hr⟩ := hS
  obtain ⟨x, hxN, hxr, hx1⟩ := exists_step_eq_one_mod m r N
  rw [← hx1]
  exact hclosed x hxN.le (hxr ▸ hr)

/-- Hence two nonempty residue sets that are both closed under `step` (for large arguments) are
never disjoint: no congruence invariant, for any modulus, can keep two orbits apart. -/
theorem not_disjoint_of_closed (m : ℕ) [NeZero m] (N : ℕ) (S T : Set (ZMod m))
    (hS : S.Nonempty) (hT : T.Nonempty)
    (hcS : ∀ x ≥ N, (x : ZMod m) ∈ S → (step x : ZMod m) ∈ S)
    (hcT : ∀ x ≥ N, (x : ZMod m) ∈ T → (step x : ZMod m) ∈ T) : ¬ Disjoint S T := fun h =>
  Set.disjoint_left.mp h (one_mem_of_closed m N S hS hcS) (one_mem_of_closed m N T hT hcT)

/-! ### Disproof interface -/

theorem le_step (y : ℕ) : y ≤ step y := by
  unfold step; exact Nat.le_add_right_of_le (Nat.le_add_right _ _)

theorem one_le_iterate {a : ℕ} (ha : 1 ≤ a) (n : ℕ) : 1 ≤ (step^[n]) a := by
  induction n with
  | zero => exact ha
  | succ n ih => rw [Function.iterate_succ_apply']; exact ih.trans (le_step _)

/-- To refute the target it suffices to exhibit two starts `≥ 1` whose orbits have no common term. -/
theorem disproof_of_no_common_term {a b : ℕ} (ha : 1 ≤ a) (hb : 1 ≤ b)
    (h : ∀ i j : ℕ, (step^[i]) a ≠ (step^[j]) b) :
    ¬ (type_of% @OMA.S_oeis_a269304.main) := fun hm => by
  obtain ⟨i, j, hij⟩ := hm a b ha hb
  exact h i j (by simpa using hij 0)

/-- A forward-invariant property that holds at one start and never on the orbit of another
start refutes the target. -/
theorem disproof_of_invariant {a b : ℕ} (ha : 1 ≤ a) (hb : 1 ≤ b) (P : ℕ → Prop)
    (hP : ∀ x, P x → P (step x)) (hPa : P a) (hPb : ∀ j, ¬ P ((step^[j]) b)) :
    ¬ (type_of% @OMA.S_oeis_a269304.main) := by
  have hall : ∀ i, P ((step^[i]) a) := by
    intro i
    induction i with
    | zero => exact hPa
    | succ i ih => rw [Function.iterate_succ_apply']; exact hP _ ih
  exact disproof_of_no_common_term ha hb fun i j hij => hPb j (hij ▸ hall i)

/-- Variant with a property that is only invariant above a threshold `N` and holds on the orbit of
`a` from some time on. -/
theorem disproof_of_eventual_invariant {a b : ℕ} (ha : 1 ≤ a) (hb : 1 ≤ b) (N i₀ : ℕ)
    (P : ℕ → Prop) (hP : ∀ x ≥ N, P x → P (step x)) (hN : N ≤ (step^[i₀]) a)
    (hPa : P ((step^[i₀]) a)) (hPb : ∀ j, (step^[i₀]) a ≤ (step^[j]) b → ¬ P ((step^[j]) b)) :
    ¬ (type_of% @OMA.S_oeis_a269304.main) := by
  intro hm
  obtain ⟨i, j, hij⟩ := hm ((step^[i₀]) a) b (one_le_iterate ha i₀) hb
  have key : ∀ k, N ≤ (step^[k]) ((step^[i₀]) a) ∧ (step^[i₀]) a ≤ (step^[k]) ((step^[i₀]) a) ∧
      P ((step^[k]) ((step^[i₀]) a)) := by
    intro k
    induction k with
    | zero => exact ⟨hN, le_rfl, hPa⟩
    | succ k ih =>
      rw [Function.iterate_succ_apply']
      exact ⟨ih.1.trans (le_step _), ih.2.1.trans (le_step _), hP _ ih.1 ih.2.2⟩
  have h0 := hij 0
  simp only [Nat.add_zero] at h0
  obtain ⟨_, hle, hPk⟩ := key i
  rw [h0] at hle hPk
  exact hPb j hle hPk

end OMA.A269304.NoGo
