import OMAStatements.S_oeis_a269304
import A269304.Vendor.MaxPrimeFac
import Mathlib.Order.Monotone.Basic

/-!
# Basic facts about the A269304 step map

All statements are about the official `OMA.S_oeis_a269304.step`
(`step n = n + n / max 1 (n.primeFactors.sup id) + 1`).

* `gpf_eq_maxPrimeFac`: the inline gpf agrees with `Nat.maxPrimeFac` for `1 ≤ n`.
* `step_eq`: `step n = n + n / n.maxPrimeFac + 1` for `1 ≤ n`.
* `lt_step`, `iterate_strictMono`: orbits are strictly increasing.
* `step_prime_mul`: `step (p * k) = (p + 1) * k + 1` for a prime `p` and a `p`-smooth `k ≥ 1`.
* `Meets a b := ∃ i j, step^[i] a = step^[j] b`: equivalent to the target's tail condition
  (`meets_iff_tail`), an equivalence relation (`meets_equivalence`), invariant along orbits.
* `main_iff_meets_one`: the official target is equivalent to `∀ a, Meets a 1`.
-/

namespace OMA.A269304

open OMA.S_oeis_a269304

/-! ### The greatest prime factor -/

/-- The inline greatest prime factor of the official statement is `Nat.maxPrimeFac` for `n ≥ 1`. -/
theorem gpf_eq_maxPrimeFac {n : ℕ} (hn : 1 ≤ n) :
    max 1 (n.primeFactors.sup id) = n.maxPrimeFac := by
  rcases Nat.lt_or_ge 1 n with h1 | h1
  · have hne : n ≠ 0 := by omega
    have hle : n.primeFactors.sup id ≤ n.maxPrimeFac :=
      Finset.sup_le fun p hp => by
        rw [Nat.mem_primeFactors_of_ne_zero hne] at hp
        exact Nat.le_maxPrimeFac hne hp.1 hp.2
    have hmem : n.maxPrimeFac ∈ n.primeFactors :=
      (Nat.mem_primeFactors_of_ne_zero hne).2
        ⟨Nat.prime_maxPrimeFac_of_one_lt h1, Nat.maxPrimeFac_dvd⟩
    have hge : n.maxPrimeFac ≤ n.primeFactors.sup id := Finset.le_sup (f := id) hmem
    have h2 : 1 < n.maxPrimeFac := (Nat.prime_maxPrimeFac_of_one_lt h1).one_lt
    omega
  · have : n = 1 := by omega
    subst this
    simp

/-- `step` in terms of `Nat.maxPrimeFac`. -/
theorem step_eq {n : ℕ} (hn : 1 ≤ n) : step n = n + n / n.maxPrimeFac + 1 := by
  unfold step
  rw [gpf_eq_maxPrimeFac hn]

@[simp] theorem step_zero : step 0 = 1 := by simp [step]

@[simp] theorem step_one : step 1 = 3 := by simp [step]

/-- `step` is strictly inflationary (for every `n`, including `0`). -/
theorem lt_step (n : ℕ) : n < step n :=
  Nat.lt_succ_of_le (Nat.le_add_right _ _)

theorem one_le_step (n : ℕ) : 1 ≤ step n := by
  have := lt_step n
  omega

theorem one_le_iterate {a : ℕ} (ha : 1 ≤ a) (i : ℕ) : 1 ≤ step^[i] a := by
  induction i with
  | zero => simpa using ha
  | succ i _ => rw [Function.iterate_succ_apply']; exact one_le_step _

/-- Every orbit is strictly increasing. -/
theorem iterate_strictMono (a : ℕ) : StrictMono fun i => step^[i] a :=
  strictMono_nat_of_lt_succ fun i => by
    simp only [Function.iterate_succ_apply']
    exact lt_step _

theorem iterate_lt_iterate_iff (a : ℕ) {i j : ℕ} : step^[i] a < step^[j] a ↔ i < j :=
  (iterate_strictMono a).lt_iff_lt

theorem iterate_injective (a : ℕ) : Function.Injective fun i => step^[i] a :=
  (iterate_strictMono a).injective

/-- `i ≤ step^[i] a`: the orbit grows at least by one per step. -/
theorem add_le_iterate (a i : ℕ) : a + i ≤ step^[i] a := by
  induction i with
  | zero => simp
  | succ i ih =>
    rw [Function.iterate_succ_apply']
    have := lt_step (step^[i] a)
    omega

/-- For a prime `p` and a `p`-smooth `k ≥ 1`, `step (p * k) = (p + 1) * k + 1`. -/
theorem step_prime_mul {p k : ℕ} (hp : p.Prime) (hk : 1 ≤ k)
    (hsmooth : ∀ q, q.Prime → q ∣ k → q ≤ p) : step (p * k) = (p + 1) * k + 1 := by
  have hp0 : p ≠ 0 := hp.ne_zero
  have hk0 : k ≠ 0 := by omega
  have hpk : 1 ≤ p * k := Nat.one_le_iff_ne_zero.2 (Nat.mul_ne_zero hp0 hk0)
  have hkle : k.maxPrimeFac ≤ p := by
    rcases Nat.lt_or_ge 1 k with h1 | h1
    · exact (Nat.maxPrimeFac_le_iff h1).2 hsmooth
    · have : k = 1 := by omega
      subst this
      simpa using hp.one_lt.le
  have hgpf : (p * k).maxPrimeFac = p := by
    rw [Nat.maxPrimeFac_mul hp0 hk0, hp.maxPrimeFac_eq_self]
    exact max_eq_left hkle
  rw [step_eq hpk, hgpf, Nat.mul_div_cancel_left k hp.pos, Nat.add_mul, Nat.one_mul]

/-- On a prime, `step p = p + 2`. -/
theorem step_prime {p : ℕ} (hp : p.Prime) : step p = p + 2 := by
  have := step_prime_mul (k := 1) hp le_rfl (fun q hq hd => by
    have := Nat.le_of_dvd one_pos hd; have := hq.two_le; omega)
  simpa using this

/-! ### Meeting orbits -/

/-- Two starts meet if their forward orbits share a term. -/
def Meets (a b : ℕ) : Prop := ∃ i j : ℕ, step^[i] a = step^[j] b

theorem iterate_comm (i j a : ℕ) : step^[i] (step^[j] a) = step^[j] (step^[i] a) :=
  Function.Commute.iterate_iterate_self step i j a

/-- `Meets` is exactly the tail condition of the official statement. -/
theorem meets_iff_tail (a b : ℕ) :
    Meets a b ↔ ∃ i j : ℕ, ∀ k : ℕ, (step^[i + k]) a = (step^[j + k]) b := by
  constructor
  · rintro ⟨i, j, h⟩
    refine ⟨i, j, fun k => ?_⟩
    rw [Nat.add_comm i k, Nat.add_comm j k, Function.iterate_add_apply,
      Function.iterate_add_apply, h]
  · rintro ⟨i, j, h⟩
    exact ⟨i, j, by simpa using h 0⟩

@[refl] theorem Meets.refl (a : ℕ) : Meets a a := ⟨0, 0, rfl⟩

@[symm] theorem Meets.symm {a b : ℕ} (h : Meets a b) : Meets b a := by
  obtain ⟨i, j, h⟩ := h
  exact ⟨j, i, h.symm⟩

theorem Meets.trans {a b c : ℕ} (hab : Meets a b) (hbc : Meets b c) : Meets a c := by
  obtain ⟨i, j, h1⟩ := hab
  obtain ⟨u, v, h2⟩ := hbc
  refine ⟨u + i, j + v, ?_⟩
  rw [Function.iterate_add_apply, h1, iterate_comm, h2, iterate_comm,
    ← Function.iterate_add_apply, Nat.add_comm v j]

theorem meets_equivalence : Equivalence Meets :=
  ⟨Meets.refl, Meets.symm, Meets.trans⟩

theorem meets_comm (a b : ℕ) : Meets a b ↔ Meets b a := ⟨Meets.symm, Meets.symm⟩

/-- A start meets any point of its own orbit. -/
theorem meets_iterate (a n : ℕ) : Meets a (step^[n] a) := ⟨n, 0, rfl⟩

theorem meets_step (a : ℕ) : Meets a (step a) := ⟨1, 0, rfl⟩

/-- `Meets` is invariant under moving along the orbit (left argument). -/
theorem meets_iterate_left_iff (a b n : ℕ) : Meets (step^[n] a) b ↔ Meets a b :=
  ⟨fun h => (meets_iterate a n).trans h, fun h => (meets_iterate a n).symm.trans h⟩

theorem meets_step_left_iff (a b : ℕ) : Meets (step a) b ↔ Meets a b :=
  meets_iterate_left_iff a b 1

theorem meets_iterate_right_iff (a b n : ℕ) : Meets a (step^[n] b) ↔ Meets a b := by
  rw [meets_comm, meets_iterate_left_iff, meets_comm]

theorem meets_step_right_iff (a b : ℕ) : Meets a (step b) ↔ Meets a b :=
  meets_iterate_right_iff a b 1

@[simp] theorem meets_zero_one : Meets 0 1 := ⟨1, 0, by simp⟩

/-- Every pair of starts that both meet `1` satisfies the target's conclusion. -/
theorem tail_of_meets_one {a b : ℕ} (ha : Meets a 1) (hb : Meets b 1) :
    ∃ i j : ℕ, ∀ k : ℕ, (step^[i + k]) a = (step^[j + k]) b :=
  (meets_iff_tail a b).1 (ha.trans hb.symm)

/-- The official target is equivalent to: every positive start meets the orbit of `1`. -/
theorem main_iff_meets_one :
    type_of% @OMA.S_oeis_a269304.main ↔ ∀ a : ℕ, 1 ≤ a → Meets a 1 := by
  constructor
  · intro h a ha
    exact (meets_iff_tail a 1).2 (h a 1 ha le_rfl)
  · intro h a b ha hb
    exact tail_of_meets_one (h a ha) (h b hb)

/-- The official target is equivalent to: all pairs of naturals (including `0`) meet. -/
theorem main_iff_meets_all :
    type_of% @OMA.S_oeis_a269304.main ↔ ∀ a b : ℕ, Meets a b := by
  rw [main_iff_meets_one]
  constructor
  · intro h a b
    have h' : ∀ a, Meets a 1 := fun a => by
      rcases Nat.eq_zero_or_pos a with rfl | ha
      · exact meets_zero_one
      · exact h a ha
    exact (h' a).trans (h' b).symm
  · intro h a _
    exact h a 1

end OMA.A269304
