import OMAStatements.S_oeis_a269304
import Mathlib.Order.Monotone.Basic
import Mathlib.Algebra.Order.Group.Int
import Mathlib.Tactic.NormNum.Basic

/-!
# Cutoff exits and the clock-lag criterion (session 5, 2026-12-10)

Self-contained (official statement + Mathlib only; follows the Left to Solve checker rules).
Kernel-checked versions of claims that the task brief (section 4.2) lists as Lean-checked by other agents
but for which no public Lean code exists (`no_bounded_meeting_of_distinct_cutoff_exits`,
`meeting_iff_eventually_constant_cutoff_lag`, `meeting_of_eventually_nondecreasing_cutoff_lag`):

* `exitIdx a M`: the first index `i` with `M < step^[i] a`; `lag a b M = exitIdx b M - exitIdx a M` (in `ℤ`).
* `no_common_term_le_of_exits_ne`: distinct exit terms above `M` exclude a common term `≤ M`.
* `lag_drop`: at an exit term of the orbit of `a` that is not on the orbit of `b`, the lag drops by one.
* `meets_iff_lag_eventually_const`, `meets_of_lag_monotone`, `meets_of_lag_antitone`: two orbits meet iff
  the lag is eventually constant, iff it is eventually monotone (either direction). So a disproof is
  equivalent to showing that the lag of some pair moves both ways at arbitrarily large cutoffs.
-/

namespace OMA.A269304.Lag

open OMA.S_oeis_a269304

theorem lt_step (x : ℕ) : x < step x := by
  unfold step; exact Nat.lt_succ_of_le (Nat.le_add_right _ _)

theorem iterate_strictMono (a : ℕ) : StrictMono fun n => (step^[n]) a :=
  strictMono_nat_of_lt_succ fun n => by
    simp only [Function.iterate_succ_apply']; exact lt_step _

theorem iterate_le_iterate (a : ℕ) {k n : ℕ} (h : k ≤ n) : (step^[k]) a ≤ (step^[n]) a :=
  (iterate_strictMono a).monotone h

theorem le_iterate (a i : ℕ) : i ≤ (step^[i]) a := by
  induction i with
  | zero => exact Nat.zero_le _
  | succ i ih => rw [Function.iterate_succ_apply']; exact Nat.succ_le_of_lt (ih.trans_lt (lt_step _))

theorem exists_gt (a M : ℕ) : ∃ i, M < (step^[i]) a :=
  ⟨M + 1, Nat.lt_of_lt_of_le (Nat.lt_succ_self M) (le_iterate a (M + 1))⟩

/-- The cutoff exit: the first index at which the orbit of `a` exceeds `M`. -/
def exitIdx (a M : ℕ) : ℕ := Nat.find (exists_gt a M)

theorem lt_exit (a M : ℕ) : M < (step^[exitIdx a M]) a := Nat.find_spec (exists_gt a M)

theorem le_of_lt_exit {a M k : ℕ} (hk : k < exitIdx a M) : (step^[k]) a ≤ M :=
  Nat.le_of_not_lt (Nat.find_min (exists_gt a M) hk)

theorem exitIdx_eq {a M n : ℕ} (h1 : M < (step^[n]) a) (h2 : ∀ k < n, (step^[k]) a ≤ M) :
    exitIdx a M = n := by
  unfold exitIdx
  rw [Nat.find_eq_iff]
  exact ⟨h1, fun k hk => Nat.not_lt.mpr (h2 k hk)⟩

/-- Exits are computed from any orbit point at or below the cutoff. -/
theorem exitIdx_iterate {a M i : ℕ} (h : (step^[i]) a ≤ M) :
    exitIdx a M = i + exitIdx ((step^[i]) a) M := by
  apply exitIdx_eq
  · rw [Nat.add_comm, Function.iterate_add_apply]; exact lt_exit _ _
  · intro k hk
    rcases Nat.lt_or_ge k i with hki | hki
    · exact (iterate_le_iterate a hki.le).trans h
    · obtain ⟨t, rfl⟩ := Nat.exists_eq_add_of_le hki
      rw [Nat.add_comm, Function.iterate_add_apply]
      exact le_of_lt_exit (by omega)

theorem exit_term_eq {a M i : ℕ} (h : (step^[i]) a ≤ M) :
    (step^[exitIdx a M]) a = (step^[exitIdx ((step^[i]) a) M]) ((step^[i]) a) := by
  rw [exitIdx_iterate h, Nat.add_comm, Function.iterate_add_apply]

/-- Distinct cutoff exits exclude a common term at or below the cutoff. -/
theorem no_common_term_le_of_exits_ne {a b M : ℕ}
    (hne : (step^[exitIdx a M]) a ≠ (step^[exitIdx b M]) b) :
    ∀ i j, (step^[i]) a = (step^[j]) b → M < (step^[i]) a := by
  intro i j hij
  refine Nat.lt_of_not_le fun hle => hne ?_
  have hle' : (step^[j]) b ≤ M := hij ▸ hle
  rw [exit_term_eq hle, exit_term_eq hle', hij]

/-- The signed cutoff lag `C_b(M) - C_a(M)`. -/
def lag (a b M : ℕ) : ℤ := (exitIdx b M : ℤ) - exitIdx a M

theorem lag_swap (a b M : ℕ) : lag b a M = - lag a b M := by
  unfold lag; omega

/-- At the exit term `x` of the orbit of `a` above `M`, if `x` is not on the orbit of `b`,
the lag drops by one between the cutoffs `x - 1` and `x`. -/
theorem lag_drop {a b M : ℕ} (hx : ∀ j, (step^[j]) b ≠ (step^[exitIdx a M]) a) :
    M ≤ (step^[exitIdx a M]) a - 1 ∧
      lag a b ((step^[exitIdx a M]) a) = lag a b ((step^[exitIdx a M]) a - 1) - 1 := by
  set i₀ := exitIdx a M with hi₀
  set x := (step^[i₀]) a with hxdef
  have hMx : M < x := lt_exit a M
  have ha1 : exitIdx a (x - 1) = i₀ := by
    apply exitIdx_eq
    · omega
    · intro k hk; have := le_of_lt_exit (hi₀ ▸ hk : k < exitIdx a M); omega
  have ha2 : exitIdx a x = i₀ + 1 := by
    apply exitIdx_eq
    · exact iterate_strictMono a (Nat.lt_succ_self i₀)
    · intro k hk; exact iterate_le_iterate a (Nat.le_of_lt_succ hk)
  have hb : exitIdx b x = exitIdx b (x - 1) := by
    apply exitIdx_eq
    · have h1 := lt_exit b (x - 1)
      have h2 := hx (exitIdx b (x - 1))
      omega
    · intro k hk; have := le_of_lt_exit hk; omega
  refine ⟨by omega, ?_⟩
  unfold lag
  rw [ha1, ha2, hb]
  push_cast
  omega

/-- If the lag is eventually nondecreasing, the orbits meet. -/
theorem meets_of_lag_monotone {a b M₀ : ℕ}
    (hmono : ∀ M N, M₀ ≤ M → M ≤ N → lag a b M ≤ lag a b N) :
    ∃ i j, (step^[i]) a = (step^[j]) b := by
  by_contra hno
  have hx : ∀ j, (step^[j]) b ≠ (step^[exitIdx a M₀]) a := fun j h =>
    hno ⟨exitIdx a M₀, j, h.symm⟩
  obtain ⟨h1, h2⟩ := lag_drop hx
  have := hmono _ _ h1 (Nat.sub_le _ 1)
  omega

/-- If the lag is eventually nonincreasing, the orbits meet. -/
theorem meets_of_lag_antitone {a b M₀ : ℕ}
    (hanti : ∀ M N, M₀ ≤ M → M ≤ N → lag a b N ≤ lag a b M) :
    ∃ i j, (step^[i]) a = (step^[j]) b := by
  obtain ⟨i, j, h⟩ := meets_of_lag_monotone (a := b) (b := a) (M₀ := M₀) fun M N h1 h2 => by
    rw [lag_swap a b M, lag_swap a b N]; have := hanti M N h1 h2; omega
  exact ⟨j, i, h.symm⟩

/-- **Clock-lag criterion.** Two orbits meet iff the cutoff lag is eventually constant
(equivalently, eventually monotone in either direction). So the orbits are disjoint iff the lag
moves both up and down at arbitrarily large cutoffs. -/
theorem meets_iff_lag_eventually_const (a b : ℕ) :
    (∃ i j, (step^[i]) a = (step^[j]) b) ↔ ∃ d : ℤ, ∃ M₀, ∀ M ≥ M₀, lag a b M = d := by
  constructor
  · rintro ⟨i, j, h⟩
    refine ⟨(j : ℤ) - i, (step^[i]) a, fun M hM => ?_⟩
    have hb : (step^[j]) b ≤ M := h ▸ hM
    unfold lag
    rw [exitIdx_iterate hM, exitIdx_iterate hb, h]
    push_cast
    omega
  · rintro ⟨d, M₀, hd⟩
    exact meets_of_lag_monotone (M₀ := M₀) fun M N h1 h2 => by
      rw [hd M h1, hd N (h1.trans h2)]

end OMA.A269304.Lag
