import OMAReductions.R_oeis_a269304_R1
import OMAReductions.R_oeis_a269304_R4
import A269304.Sep1e13.Final

/-!
# Merge-type steps contain the core instance (session 5, 2026-12-10)

Kernel-checked versions of two conclusions of `AUDIT.md` (there verified by C code only):
* `R4_H1_core`: step R4.H1 at `336798560` is literally "the orbits of `336798560` and `1` meet".
* `R1_H2_core`: step R1.H2 implies the same (via upstream `core_meets` at `step^[2] 336798560 = 354633853`).
* `R4_H1_meeting_above_1e13`, `R1_H2_meeting_above_1e13`: combined with `no_common_term_one_B_1e13`,
  either step forces a common term of the two orbits above `10^13`.
So proving R4.H1 or R1.H2 is at least as hard as the core instance (and refuting it as hard as separating
the two orbits forever).
-/

namespace OMA.A269304.CoreSteps

open OMA.S_oeis_a269304

theorem step_two_B : (step^[2]) 336798560 = 354633853 := by decide +kernel

theorem step_three_one : (step^[3]) 1 = 7 := by decide +kernel

/-- Step R4.H1 at `n = 336798560` (even, no positive preimage) is literally the core instance. -/
theorem R4_H1_core (h : OMA.R_oeis_a269304_R4.H1) :
    ∃ i j : ℕ, (step^[i]) 336798560 = (step^[j]) 1 := by
  refine h 336798560 (by norm_num) (fun m hm hstep => ?_) (by norm_num)
  rcases Nat.lt_or_ge 2 m with h2 | h2
  · have := OMA.R_oeis_a269304_R1.odd_next h2
    omega
  · interval_cases m
    · have : step 1 = 3 := by decide +kernel
      omega
    · have : step 2 = 4 := by decide +kernel
      omega

/-- Step R1.H2 implies the core instance: `step^[2] 336798560 = 354633853` is a core number
(`≡ 1 mod 6`), so by `core_meets` it meets `7 = step^[3] 1`. -/
theorem R1_H2_core (h : OMA.R_oeis_a269304_R1.H2) :
    ∃ i j : ℕ, (step^[i]) 336798560 = (step^[j]) 1 := by
  obtain ⟨i, j, hij⟩ := OMA.R_oeis_a269304_R1.core_meets h 354633853 (by norm_num)
  refine ⟨i + 2, j + 3, ?_⟩
  rw [Function.iterate_add_apply, Function.iterate_add_apply, step_two_B, step_three_one, hij]

/-- With the kernel-checked separation up to `10^13`: if R4.H1 or R1.H2 holds, the orbits of `1`
and `336798560` meet, and only above `10^13`. -/
theorem core_meeting_above_1e13 {i j : ℕ} (h : (step^[i]) 336798560 = (step^[j]) 1) :
    10000000000000 < (step^[j]) 1 :=
  OMA.A269304.no_common_term_one_B_1e13 j i h.symm

theorem R4_H1_meeting_above_1e13 (h : OMA.R_oeis_a269304_R4.H1) :
    ∃ i j : ℕ, (step^[i]) 336798560 = (step^[j]) 1 ∧ 10000000000000 < (step^[j]) 1 := by
  obtain ⟨i, j, hij⟩ := R4_H1_core h
  exact ⟨i, j, hij, core_meeting_above_1e13 hij⟩

theorem R1_H2_meeting_above_1e13 (h : OMA.R_oeis_a269304_R1.H2) :
    ∃ i j : ℕ, (step^[i]) 336798560 = (step^[j]) 1 ∧ 10000000000000 < (step^[j]) 1 := by
  obtain ⟨i, j, hij⟩ := R1_H2_core h
  exact ⟨i, j, hij, core_meeting_above_1e13 hij⟩

end OMA.A269304.CoreSteps
