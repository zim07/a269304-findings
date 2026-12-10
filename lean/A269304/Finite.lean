import A269304.Basic
import Mathlib.Data.Nat.Prime.Factorial

/-!
# A kernel-checked finite instance of the A269304 conjecture

We write a computable checker for "every start `a ≤ N` meets the orbit of `1`" and prove it sound.
The checker is evaluated by the kernel (`decide +kernel`, no `native_decide`).

* `trial`: greatest prime factor by trial division with a 2-3 wheel (`trial_spec`).
* `strip`: removes all prime factors `≤ B` using `gcd` with `B !` (GMP-accelerated in the kernel).
  For `n < (B+1)^2` a nontrivial remainder is the greatest prime factor (`gpf_of_strip`).
* `gpfC`, `stepC`: computable gpf / step, `0` signals failure (`gpfC_spec`, `stepC_spec`).
* A finite set of naturals is a bitset `L : ℕ`; `Good L` says every element meets `1`.
* `orbitBits`: the orbit of `1` below `M` as a bitset. `walk`: follows the orbit of `x` until a
  known point and records the path. `allMeet`: runs `walk` from `N` down to `1`.
* `check_sound : check N M B = true → ∀ a, 1 ≤ a → a ≤ N → Meets a 1`.

All loops are written with `Nat.rec` and raw `Nat.add/mul/div/mod/gcd/beq/blt` so that kernel
evaluation is fast; equation lemmas restate them with ordinary notation.
-/

namespace OMA.A269304

open OMA.S_oeis_a269304

/-! ### The 2-3 wheel of trial divisors -/

/-- Admissible trial divisors: `2`, `3`, and numbers `≥ 5` that are `±1 mod 6`. -/
def WheelOK (d : ℕ) : Prop := d = 2 ∨ d = 3 ∨ (5 ≤ d ∧ (d % 6 = 1 ∨ d % 6 = 5))

/-- The next trial divisor: `2, 3, 5, 7, 11, 13, 17, 19, 23, 25, ...`. -/
def nxt (d : ℕ) : ℕ :=
  cond (Nat.blt d 5) (cond (Nat.beq d 2) 3 5)
    (cond (Nat.beq (Nat.mod d 6) 5) (Nat.add d 2) (Nat.add d 4))

theorem nxt_eq (d : ℕ) : nxt d =
    if d < 5 then (if d = 2 then 3 else 5) else if d % 6 = 5 then d + 2 else d + 4 := by
  simp only [nxt, cond_eq_ite, Nat.blt_eq, Nat.beq_eq]
  rfl

theorem prime_eq_of_dvd {p q : ℕ} (hp : p.Prime) (hq : 2 ≤ q) (h : q ∣ p) : p = q :=
  ((hp.eq_one_or_self_of_dvd q h).resolve_left (by omega)).symm

/-- No prime is skipped by the wheel. -/
theorem nxt_spec {d : ℕ} (hd : WheelOK d) :
    WheelOK (nxt d) ∧ d < nxt d ∧ ∀ p, p.Prime → d < p → p < nxt d → False := by
  rw [nxt_eq]
  unfold WheelOK at hd ⊢
  rcases hd with rfl | rfl | ⟨h5, h6 | h6⟩
  · refine ⟨by simp, by simp, fun p _ h1 h2 => ?_⟩
    simp at h2
    omega
  · refine ⟨by simp, by simp, fun p hp h1 h2 => ?_⟩
    simp at h2
    have := prime_eq_of_dvd hp le_rfl (Nat.dvd_of_mod_eq_zero (by omega : p % 2 = 0))
    omega
  · have hne : ¬ d % 6 = 5 := by omega
    have hlt : ¬ d < 5 := by omega
    simp only [hne, hlt, ↓reduceIte]
    refine ⟨by omega, by omega, fun p hp h1 h2 => ?_⟩
    rcases (by omega : p % 2 = 0 ∨ p % 3 = 0) with h | h
    · have := prime_eq_of_dvd hp le_rfl (Nat.dvd_of_mod_eq_zero h); omega
    · have := prime_eq_of_dvd hp (by omega) (Nat.dvd_of_mod_eq_zero h); omega
  · have hlt : ¬ d < 5 := by omega
    simp only [h6, hlt, ↓reduceIte]
    refine ⟨by omega, by omega, fun p hp h1 h2 => ?_⟩
    have := prime_eq_of_dvd hp le_rfl (Nat.dvd_of_mod_eq_zero (by omega : p % 2 = 0))
    omega

theorem WheelOK.two_le {d : ℕ} (hd : WheelOK d) : 2 ≤ d := by
  unfold WheelOK at hd
  omega

/-! ### Trial division -/

/-- Trial division loop. State: `m` (unfactored part), `d` (trial divisor), `best` (last prime
removed). Returns `0` when the fuel runs out. -/
def trial (fuel : ℕ) : ℕ → ℕ → ℕ → ℕ :=
  Nat.rec (motive := fun _ => ℕ → ℕ → ℕ → ℕ) (fun _ _ _ => 0)
    (fun _ ih m d best =>
      cond (Nat.blt m (Nat.mul d d)) (cond (Nat.beq m 1) best m)
        (cond (Nat.beq (Nat.mod m d) 0) (ih (Nat.div m d) d d) (ih m (nxt d) best))) fuel

theorem trial_zero (m d best : ℕ) : trial 0 m d best = 0 := rfl

theorem trial_succ (f m d best : ℕ) : trial (f + 1) m d best =
    if m < d * d then (if m = 1 then best else m)
    else if m % d = 0 then trial f (m / d) d d else trial f m (nxt d) best := by
  have e : trial (f + 1) m d best = cond (Nat.blt m (Nat.mul d d)) (cond (Nat.beq m 1) best m)
      (cond (Nat.beq (Nat.mod m d) 0) (trial f (Nat.div m d) d d) (trial f m (nxt d) best)) := rfl
  rw [e]
  simp only [cond_eq_ite, Nat.blt_eq, Nat.beq_eq]
  rfl

theorem prime_of_dvd_of_forall {m d : ℕ} (hd : 2 ≤ d) (hdm : d ∣ m)
    (hpf : ∀ p, p.Prime → p ∣ m → d ≤ p) : d.Prime := by
  rw [Nat.prime_def_minFac]
  refine ⟨hd, ?_⟩
  have hq := Nat.minFac_prime (show d ≠ 1 by omega)
  have h1 := hpf _ hq (Nat.dvd_trans (Nat.minFac_dvd d) hdm)
  have h2 := Nat.minFac_le (show 0 < d by omega)
  omega

/-- Correctness of trial division (whenever it returns a nonzero value). -/
theorem trial_spec (n : ℕ) : ∀ (fuel m d best : ℕ), 1 ≤ m → WheelOK d → 1 ≤ best → best ≤ d →
    (∀ p, p.Prime → p ∣ m → d ≤ p) → n.maxPrimeFac = max best m.maxPrimeFac →
    trial fuel m d best ≠ 0 → trial fuel m d best = n.maxPrimeFac := by
  intro fuel
  induction fuel with
  | zero => intro m d best _ _ _ _ _ _ h; exact absurd rfl h
  | succ f ih =>
    intro m d best hm hd hb hbd hpf hmax hne
    have hd2 := hd.two_le
    rw [trial_succ] at hne ⊢
    split_ifs at hne ⊢ with h1 h2 h3
    · subst h2
      rw [hmax, Nat.maxPrimeFac_one]
      exact (max_eq_left hb).symm
    · have hmp : m.Prime := by
        by_contra hnp
        have hq := Nat.minFac_prime (show m ≠ 1 from h2)
        have hsq := Nat.minFac_sq_le_self (show 0 < m by omega) hnp
        have h4 := hpf _ hq (Nat.minFac_dvd m)
        have h5 : d * d ≤ m.minFac * m.minFac := Nat.mul_le_mul h4 h4
        rw [pow_two] at hsq
        omega
      have hdm : d ≤ m := hpf m hmp dvd_rfl
      rw [hmax, hmp.maxPrimeFac_eq_self]
      exact (max_eq_right (by omega)).symm
    · have hdvd : d ∣ m := Nat.dvd_of_mod_eq_zero h3
      have hdp : d.Prime := prime_of_dvd_of_forall hd2 hdvd hpf
      have hmd : d ≤ m / d := (Nat.le_div_iff_mul_le (by omega)).2 (by omega)
      refine ih (m / d) d d (by omega) hd (by omega) le_rfl ?_ ?_ hne
      · intro p hp hpd
        exact hpf p hp (Nat.dvd_trans hpd (Nat.div_dvd_of_dvd hdvd))
      · have key := Nat.maxPrimeFac_mul (m := d) (n := m / d) hdp.ne_zero (by omega)
        rw [Nat.mul_div_cancel' hdvd, hdp.maxPrimeFac_eq_self] at key
        rw [hmax, key]
        exact max_eq_right (le_max_of_le_left hbd)
    · obtain ⟨hok, hlt, hgap⟩ := nxt_spec hd
      refine ih m (nxt d) best hm hok hb (by omega) ?_ hmax hne
      intro p hp hpm
      have h4 := hpf p hp hpm
      rcases Nat.lt_or_ge p (nxt d) with h | h
      · rcases Nat.eq_or_lt_of_le h4 with h' | h'
        · subst h'
          exact absurd (Nat.mod_eq_zero_of_dvd hpm) h3
        · exact (hgap p hp h' h).elim
      · exact h

theorem trial_start {n : ℕ} (hn : 1 ≤ n) (fuel : ℕ) (h : trial fuel n 2 1 ≠ 0) :
    trial fuel n 2 1 = n.maxPrimeFac := by
  refine trial_spec n fuel n 2 1 hn (Or.inl rfl) le_rfl (by omega)
    (fun p hp _ => hp.two_le) ?_ h
  have : 1 ≤ n.maxPrimeFac := Nat.one_le_maxPrimeFac_iff.2 hn
  exact (max_eq_right this).symm

/-! ### Removing small prime factors with one `gcd` -/

/-- Divide `s` by `gcd s F` until it is coprime to `F`. Returns `0` when the fuel runs out. -/
def strip (F fuel : ℕ) : ℕ → ℕ :=
  Nat.rec (motive := fun _ => ℕ → ℕ) (fun _ => 0)
    (fun _ ih s => cond (Nat.beq (Nat.gcd s F) 1) s (ih (Nat.div s (Nat.gcd s F)))) fuel

theorem strip_succ (F f s : ℕ) :
    strip F (f + 1) s = if Nat.gcd s F = 1 then s else strip F f (s / Nat.gcd s F) := by
  have e : strip F (f + 1) s =
      cond (Nat.beq (Nat.gcd s F) 1) s (strip F f (Nat.div s (Nat.gcd s F))) := rfl
  rw [e]
  simp only [cond_eq_ite, Nat.beq_eq]
  rfl

theorem strip_spec (F n : ℕ) : ∀ fuel s, s ∣ n → (∀ p, p.Prime → p ∣ n → ¬ p ∣ F → p ∣ s) →
    strip F fuel s ≠ 0 → Nat.gcd (strip F fuel s) F = 1 ∧ strip F fuel s ∣ n ∧
      ∀ p, p.Prime → p ∣ n → ¬ p ∣ F → p ∣ strip F fuel s := by
  intro fuel
  induction fuel with
  | zero => intro s _ _ h; exact absurd rfl h
  | succ f ih =>
    intro s hs hp hne
    rw [strip_succ] at hne ⊢
    split_ifs at hne ⊢ with hg
    · exact ⟨hg, hs, hp⟩
    · refine ih (s / Nat.gcd s F) (Nat.dvd_trans (Nat.div_dvd_of_dvd (Nat.gcd_dvd_left s F)) hs)
        ?_ hne
      intro p hpp hpn hpF
      have hps := hp p hpp hpn hpF
      rw [← Nat.mul_div_cancel' (Nat.gcd_dvd_left s F)] at hps
      rcases (Nat.Prime.dvd_mul hpp).1 hps with h | h
      · exact absurd (Nat.dvd_trans h (Nat.gcd_dvd_right s F)) hpF
      · exact h

/-- If `n < (B+1)^2` and `s > 1` is what is left of `n` after removing all prime factors `≤ B`,
then `s` is the greatest prime factor of `n`. -/
theorem gpf_of_strip {B n s : ℕ} (hn1 : 1 ≤ n) (hn : n < (B + 1) * (B + 1)) (hs : 1 < s)
    (hg : Nat.gcd s B.factorial = 1) (hsn : s ∣ n)
    (hrest : ∀ p, p.Prime → p ∣ n → ¬ p ∣ B.factorial → p ∣ s) : s = n.maxPrimeFac := by
  have hbig : ∀ q, q.Prime → q ∣ s → B < q := by
    intro q hq hqs
    by_contra hle
    have h1 : q ∣ B.factorial := (Nat.Prime.dvd_factorial hq).2 (by omega)
    have h2 : q ∣ Nat.gcd s B.factorial := Nat.dvd_gcd hqs h1
    rw [hg] at h2
    exact hq.one_lt.ne' (Nat.dvd_one.1 h2)
  have hsn' : s ≤ n := Nat.le_of_dvd (by omega) hsn
  have hsp : s.Prime := by
    by_contra hnp
    have hq := Nat.minFac_prime (show s ≠ 1 by omega)
    have hsq := Nat.minFac_sq_le_self (show 0 < s by omega) hnp
    have h4 := hbig _ hq (Nat.minFac_dvd s)
    have h5 : (B + 1) * (B + 1) ≤ s.minFac * s.minFac := Nat.mul_le_mul h4 h4
    rw [pow_two] at hsq
    omega
  have hBs : B < s := hbig s hsp dvd_rfl
  apply le_antisymm
  · exact Nat.le_maxPrimeFac (by omega) hsp hsn
  · refine (Nat.maxPrimeFac_le_iff (by omega)).2 fun p hp hpn => ?_
    by_cases hpF : p ∣ B.factorial
    · have := (Nat.Prime.dvd_factorial hp).1 hpF
      omega
    · exact Nat.le_of_dvd (by omega) (hrest p hp hpn hpF)

/-! ### Computable gpf and step -/

/-- Computable greatest prime factor (`0` signals failure). -/
def gpfC (B n : ℕ) : ℕ :=
  cond (Nat.blt n (Nat.mul (Nat.add B 1) (Nat.add B 1)))
    (cond (Nat.blt 1 (strip (Nat.factorial B) 64 n)) (strip (Nat.factorial B) 64 n)
      (trial n n 2 1))
    (trial n n 2 1)

theorem gpfC_eq (B n : ℕ) : gpfC B n =
    if n < (B + 1) * (B + 1) then
      (if 1 < strip B.factorial 64 n then strip B.factorial 64 n else trial n n 2 1)
    else trial n n 2 1 := by
  simp only [gpfC, cond_eq_ite, Nat.blt_eq]
  rfl

theorem gpfC_spec {B n : ℕ} (hn : 1 ≤ n) (h : gpfC B n ≠ 0) : gpfC B n = n.maxPrimeFac := by
  rw [gpfC_eq] at h ⊢
  split_ifs at h ⊢ with h1 h2
  · obtain ⟨hg, hsn, hrest⟩ := strip_spec B.factorial n 64 n dvd_rfl
      (fun p _ hpn _ => hpn) (by omega)
    exact gpf_of_strip hn h1 h2 hg hsn hrest
  · exact trial_start hn n h
  · exact trial_start hn n h

/-- Computable step (`0` signals failure). -/
def stepC (B n : ℕ) : ℕ :=
  cond (Nat.beq (gpfC B n) 0) 0 (Nat.add (Nat.add n (Nat.div n (gpfC B n))) 1)

theorem stepC_spec {B n : ℕ} (hn : 1 ≤ n) (h : stepC B n ≠ 0) : stepC B n = step n := by
  have e : stepC B n = if gpfC B n = 0 then 0 else n + n / gpfC B n + 1 := by
    simp only [stepC, cond_eq_ite, Nat.beq_eq]
    rfl
  rw [e] at h ⊢
  split_ifs at h ⊢ with hg
  · exact absurd rfl h
  · rw [gpfC_spec hn hg, step_eq hn]

/-! ### Bitsets of numbers known to meet `1` -/

/-- Membership in a bitset. -/
def bitAt (L x : ℕ) : Bool := Nat.beq (Nat.mod (Nat.shiftRight L x) 2) 1

/-- Insertion into a bitset. -/
def setBit (L x : ℕ) : ℕ := Nat.lor L (Nat.pow 2 x)

theorem bitAt_eq (L x : ℕ) : bitAt L x = L.testBit x := by
  rw [Nat.testBit_eq_decide_div_mod_eq]
  have : bitAt L x = Nat.beq (L / 2 ^ x % 2) 1 := by
    simp only [bitAt]
    rw [← Nat.shiftRight_eq_div_pow]
    rfl
  rw [this]
  rcases Nat.mod_two_eq_zero_or_one (L / 2 ^ x) with h | h <;> rw [h] <;> rfl

theorem testBit_setBit (L x y : ℕ) : (setBit L x).testBit y = (L.testBit y || decide (x = y)) := by
  show (L ||| 2 ^ x).testBit y = _
  rw [Nat.testBit_or, Nat.testBit_two_pow]

/-- Every element of the bitset meets the orbit of `1`. -/
def Good (L : ℕ) : Prop := ∀ v, L.testBit v = true → Meets v 1

theorem good_zero : Good 0 := fun v h => by simp at h

theorem Good.setBit {L x : ℕ} (hL : Good L) (hx : Meets x 1) : Good (setBit L x) := by
  intro v hv
  rw [testBit_setBit] at hv
  rcases Bool.or_eq_true_iff.1 hv with h | h
  · exact hL v h
  · rw [decide_eq_true_eq] at h
    exact h ▸ hx

/-- The orbit of `x` (until it exceeds `M`) as a bitset. -/
def orbitBits (B M fuel : ℕ) : ℕ → ℕ → ℕ :=
  Nat.rec (motive := fun _ => ℕ → ℕ → ℕ) (fun _ L => L)
    (fun _ ih x L => cond (Nat.blt M x) L
      (cond (Nat.beq (stepC B x) 0) L (ih (stepC B x) (setBit L x)))) fuel

theorem orbitBits_succ (B M f x L : ℕ) : orbitBits B M (f + 1) x L =
    if M < x then L else if stepC B x = 0 then L else orbitBits B M f (stepC B x) (setBit L x) := by
  have e : orbitBits B M (f + 1) x L = cond (Nat.blt M x) L
      (cond (Nat.beq (stepC B x) 0) L (orbitBits B M f (stepC B x) (setBit L x))) := rfl
  rw [e]
  simp only [cond_eq_ite, Nat.blt_eq, Nat.beq_eq]

theorem orbitBits_good (B M : ℕ) : ∀ fuel x L, 1 ≤ x → Meets x 1 → Good L →
    Good (orbitBits B M fuel x L) := by
  intro fuel
  induction fuel with
  | zero => intro x L _ _ hL; exact hL
  | succ f ih =>
    intro x L hx hm hL
    rw [orbitBits_succ]
    split_ifs with h1 h2
    · exact hL
    · exact hL
    · refine ih _ _ (by omega) ?_ (hL.setBit hm)
      rw [stepC_spec hx h2, meets_step_left_iff]
      exact hm

/-- Follow the orbit of `x` until it reaches a recorded point; record the path. -/
def walk (B fuel : ℕ) : ℕ → ℕ → ℕ :=
  Nat.rec (motive := fun _ => ℕ → ℕ → ℕ) (fun _ L => L)
    (fun _ ih x L => cond (bitAt L x) L
      (cond (Nat.beq (stepC B x) 0) L
        (cond (bitAt (ih (stepC B x) L) (stepC B x)) (setBit (ih (stepC B x) L) x)
          (ih (stepC B x) L)))) fuel

theorem walk_succ (B f x L : ℕ) : walk B (f + 1) x L =
    if L.testBit x then L else if stepC B x = 0 then L else
      if (walk B f (stepC B x) L).testBit (stepC B x) then setBit (walk B f (stepC B x) L) x
      else walk B f (stepC B x) L := by
  have e : walk B (f + 1) x L = cond (bitAt L x) L
      (cond (Nat.beq (stepC B x) 0) L
        (cond (bitAt (walk B f (stepC B x) L) (stepC B x)) (setBit (walk B f (stepC B x) L) x)
          (walk B f (stepC B x) L))) := rfl
  rw [e]
  simp only [cond_eq_ite, Nat.beq_eq, bitAt_eq]

theorem walk_good (B : ℕ) : ∀ fuel x L, 1 ≤ x → Good L → Good (walk B fuel x L) := by
  intro fuel
  induction fuel with
  | zero => intro x L _ hL; exact hL
  | succ f ih =>
    intro x L hx hL
    rw [walk_succ]
    have hW := ih (stepC B x) L
    split_ifs with h1 h2 h3
    · exact hL
    · exact hL
    · have hy : 1 ≤ stepC B x := by omega
      refine (hW hy hL).setBit ?_
      have := hW hy hL _ h3
      rw [stepC_spec hx h2, meets_step_left_iff] at this
      exact this
    · exact hW (by omega) hL

/-- Run `walk` from `k` down to `1`, checking that each start gets recorded. -/
def allMeet (B fuel : ℕ) : ℕ → ℕ → Bool :=
  Nat.rec (motive := fun _ => ℕ → Bool) (fun _ => true)
    (fun k ih L => cond (bitAt (walk B fuel (Nat.add k 1) L) (Nat.add k 1))
      (ih (walk B fuel (Nat.add k 1) L)) false)

theorem allMeet_succ (B fuel k L : ℕ) : allMeet B fuel (k + 1) L =
    ((walk B fuel (k + 1) L).testBit (k + 1) && allMeet B fuel k (walk B fuel (k + 1) L)) := by
  have e : allMeet B fuel (k + 1) L = cond (bitAt (walk B fuel (k + 1) L) (k + 1))
      (allMeet B fuel k (walk B fuel (k + 1) L)) false := rfl
  rw [e, bitAt_eq]
  cases (walk B fuel (k + 1) L).testBit (k + 1) <;> rfl

theorem allMeet_sound (B fuel : ℕ) : ∀ k L, Good L → allMeet B fuel k L = true →
    ∀ a, 1 ≤ a → a ≤ k → Meets a 1 := by
  intro k
  induction k with
  | zero => intro L _ _ a ha hak; omega
  | succ k ih =>
    intro L hL h a ha hak
    rw [allMeet_succ, Bool.and_eq_true] at h
    have hW := walk_good B fuel (k + 1) L (by omega) hL
    rcases Nat.lt_or_ge a (k + 1) with h' | h'
    · exact ih _ hW h.2 a ha (by omega)
    · have : a = k + 1 := by omega
      subst this
      exact hW _ h.1

/-- The checker: every start `1 ≤ a ≤ N` meets the orbit of `1` (computed below `M`). `B` is the
trial-division bound used by `gpfC`; it should satisfy `(B+1)^2 > M` for speed. -/
def check (N M B : ℕ) : Bool := allMeet B 1000 N (orbitBits B M (M + 1) 1 0)

theorem check_sound {N M B : ℕ} (h : check N M B = true) :
    ∀ a, 1 ≤ a → a ≤ N → Meets a 1 :=
  allMeet_sound B 1000 N _ (orbitBits_good B M (M + 1) 1 0 le_rfl (Meets.refl 1) good_zero) h

/-- From `∀ a ≤ N, Meets a 1` to the official conclusion for all pairs of starts `≤ N`. -/
theorem coalesce_of_meets_one {N : ℕ} (h : ∀ a, 1 ≤ a → a ≤ N → Meets a 1) :
    ∀ a b : ℕ, 1 ≤ a → a ≤ N → 1 ≤ b → b ≤ N →
      ∃ i j : ℕ, ∀ k : ℕ, (step^[i + k]) a = (step^[j + k]) b :=
  fun a b ha haN hb hbN => tail_of_meets_one (h a ha haN) (h b hb hbN)

/-! ### Kernel-checked instances -/

theorem meets_one_of_le_100 : ∀ a, 1 ≤ a → a ≤ 100 → Meets a 1 :=
  check_sound (N := 100) (M := 150) (B := 12) (by decide +kernel)

/-- Every start `a ≤ 10000` meets the orbit of `1` (below `14000`). Kernel check, a few seconds. -/
theorem meets_one_of_le_10000 : ∀ a, 1 ≤ a → a ≤ 10000 → Meets a 1 :=
  check_sound (N := 10000) (M := 14000) (B := 118) (by decide +kernel)

/-- The conjecture holds for every pair of starts `≤ 10000`, in the official form. -/
theorem small_starts_coalesce : ∀ a b : ℕ, 1 ≤ a → a ≤ 10000 → 1 ≤ b → b ≤ 10000 →
    ∃ i j : ℕ, ∀ k : ℕ, (step^[i + k]) a = (step^[j + k]) b :=
  coalesce_of_meets_one meets_one_of_le_10000

end OMA.A269304
