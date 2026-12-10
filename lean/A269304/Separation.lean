import A269304.Basic

/-!
# Kernel-checked separation of two orbits below a cutoff

* `ExitAt X x e`: `e` is the first term of the orbit of `x` that exceeds `X`.
* `no_common_term_le`: if two orbits have different first exits above `X`, they share no term `≤ X`.
* `runH`: a computable orbit runner that *verifies* a factor certificate (the "hint stream" `H`)
  instead of searching for factors, so the kernel only does divisions and `gcd`s.
  `runH_spec : runH X fuel x H ≠ 0 → ExitAt X x (runH X fuel x H)`.

Certificate format: `H` is read as base-`W` digits (`W = 2^48`), lowest digit first. For each orbit
term `x ≤ X` the stream holds `p = gpf x`, followed by primes `q ≤ p` dividing out `x / p` until the
remaining cofactor is `≤ p`. Primality of a digit `q` is certified by `Nat.gcd q (pt k 1) = 1` and
`q < (2^k+1)^2`, where `pt k 1 = (2^k)!` is computed with a product tree (GMP-accelerated `gcd`/`mul`
in the kernel).
-/

namespace OMA.A269304

open OMA.S_oeis_a269304

/-! ### First exit above a cutoff -/

/-- `e` is the first term of the orbit of `x` that exceeds `X`. -/
def ExitAt (X x e : ℕ) : Prop := ∃ c, step^[c] x = e ∧ X < e ∧ ∀ k < c, step^[k] x ≤ X

theorem ExitAt.self {X x : ℕ} (h : X < x) : ExitAt X x x :=
  ⟨0, rfl, h, fun k hk => absurd hk (Nat.not_lt_zero k)⟩

theorem ExitAt.of_step {X x e : ℕ} (hx : x ≤ X) (h : ExitAt X (step x) e) : ExitAt X x e := by
  obtain ⟨c, hc, he, hle⟩ := h
  refine ⟨c + 1, ?_, he, fun k hk => ?_⟩
  · rw [Function.iterate_succ_apply]
    exact hc
  · rcases k with _ | k
    · simpa using hx
    · rw [Function.iterate_succ_apply]
      exact hle k (by omega)

theorem ExitAt.unique {X x e e' : ℕ} (h : ExitAt X x e) (h' : ExitAt X x e') : e = e' := by
  obtain ⟨c, hc, he, hle⟩ := h
  obtain ⟨c', hc', he', hle'⟩ := h'
  rcases lt_trichotomy c c' with hlt | rfl | hlt
  · have := hle' c hlt
    omega
  · rw [← hc, ← hc']
  · have := hle c' hlt
    omega

theorem ExitAt.trans {X Y x y e : ℕ} (h1 : ExitAt X x y) (hXY : X ≤ Y) (h2 : ExitAt Y y e) :
    ExitAt Y x e := by
  obtain ⟨c, hc, -, hle⟩ := h1
  obtain ⟨d, hd, he, hle2⟩ := h2
  refine ⟨d + c, ?_, he, fun k hk => ?_⟩
  · rw [Function.iterate_add_apply, hc, hd]
  · rcases Nat.lt_or_ge k c with h | h
    · exact (hle k h).trans hXY
    · obtain ⟨j, rfl⟩ := Nat.exists_eq_add_of_le h
      rw [add_comm, Function.iterate_add_apply, hc]
      exact hle2 j (by omega)

/-- A later term of the orbit that is still `≤ X` has the same first exit. -/
theorem ExitAt.of_iterate {X x e i : ℕ} (h : ExitAt X x e) (hi : step^[i] x ≤ X) :
    ExitAt X (step^[i] x) e := by
  obtain ⟨c, hc, he, hle⟩ := h
  have hic : i < c := by
    by_contra hci
    have : step^[c] x ≤ step^[i] x := (iterate_strictMono x).monotone (by omega)
    omega
  refine ⟨c - i, ?_, he, fun k hk => ?_⟩
  · rw [← Function.iterate_add_apply, Nat.sub_add_cancel hic.le, hc]
  · rw [← Function.iterate_add_apply]
    exact hle _ (by omega)

/-- **Distinct exits exclude a meeting below the cutoff.** -/
theorem no_common_term_le {X a b ea eb : ℕ} (ha : ExitAt X a ea) (hb : ExitAt X b eb)
    (hne : ea ≠ eb) : ∀ i j, step^[i] a = step^[j] b → X < step^[i] a := by
  intro i j hij
  by_contra hlt
  have hle : step^[i] a ≤ X := Nat.le_of_not_lt hlt
  have h1 := ha.of_iterate hle
  have h2 := hb.of_iterate (hij ▸ hle)
  rw [hij] at h1
  exact hne (h1.unique h2)

/-! ### Primality certificates by one `gcd` -/

/-- Product tree: `pt k lo = lo * (lo+1) * ... * (lo + 2^k - 1)`. -/
def pt (k : ℕ) : ℕ → ℕ :=
  Nat.rec (motive := fun _ => ℕ → ℕ) (fun lo => lo)
    (fun k ih lo => Nat.mul (ih lo) (ih (Nat.add lo (Nat.pow 2 k)))) k

theorem pt_zero (lo : ℕ) : pt 0 lo = lo := rfl

theorem pt_succ (k lo : ℕ) : pt (k + 1) lo = pt k lo * pt k (lo + 2 ^ k) := rfl

theorem dvd_pt : ∀ k lo m, lo ≤ m → m < lo + 2 ^ k → m ∣ pt k lo := by
  intro k
  induction k with
  | zero =>
    intro lo m h1 h2
    rw [pt_zero, show m = lo by simp at h2; omega]
  | succ k ih =>
    intro lo m h1 h2
    rw [pt_succ]
    rw [pow_succ] at h2
    rcases Nat.lt_or_ge m (lo + 2 ^ k) with h | h
    · exact Dvd.dvd.mul_right (ih lo m h1 h) _
    · exact Dvd.dvd.mul_left (ih (lo + 2 ^ k) m h (by omega)) _

/-- `q < (2^k+1)^2` with no prime factor `≤ 2^k` is prime. -/
theorem prime_of_gcd_pt {q k : ℕ} (h2 : 2 ≤ q) (hq : q < (2 ^ k + 1) * (2 ^ k + 1))
    (hg : Nat.gcd q (pt k 1) = 1) : q.Prime := by
  have hbig : ∀ r, r.Prime → r ∣ q → 2 ^ k < r := by
    intro r hr hrq
    by_contra hle
    have h1 : r ∣ pt k 1 := dvd_pt k 1 r hr.one_lt.le (by omega)
    have h3 : r ∣ Nat.gcd q (pt k 1) := Nat.dvd_gcd hrq h1
    rw [hg] at h3
    exact hr.one_lt.ne' (Nat.dvd_one.1 h3)
  by_contra hnp
  have hq1 : q ≠ 1 := by omega
  have hm := Nat.minFac_prime hq1
  have hsq := Nat.minFac_sq_le_self (show 0 < q by omega) hnp
  have h4 := hbig _ hm (Nat.minFac_dvd q)
  have h5 : (2 ^ k + 1) * (2 ^ k + 1) ≤ q.minFac * q.minFac := Nat.mul_le_mul h4 h4
  rw [pow_two] at hsq
  omega

/-- Primality test at level `k`. -/
def lv (k q : ℕ) : Bool :=
  Nat.blt 1 q && Nat.blt q (Nat.mul (Nat.add (Nat.pow 2 k) 1) (Nat.add (Nat.pow 2 k) 1)) &&
    Nat.beq (Nat.gcd q (pt k 1)) 1

theorem lv_sound {k q : ℕ} (h : lv k q = true) : q.Prime := by
  simp only [lv, Bool.and_eq_true, Nat.blt_eq, Nat.beq_eq] at h
  exact prime_of_gcd_pt (by omega) h.1.2 h.2

/-- The levels `k` used by `isPrimeC`. Every prime `q < (2^22+1)^2` (about `1.76·10^13`) passes at
the first level whose bound `(2^k+1)^2` exceeds it, since then `q > 2^k`. -/
def levels : List ℕ := [0, 1, 3, 5, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22]

/-- Certified primality test. -/
def isPrimeC (q : ℕ) : Bool := levels.any (fun k => lv k q)

theorem isPrimeC_sound {q : ℕ} (h : isPrimeC q = true) : q.Prime := by
  obtain ⟨k, -, hk⟩ := List.any_eq_true.1 h
  exact lv_sound hk

/-! ### The certificate-checking orbit runner -/

/-- Digit base of the hint stream. -/
def W : ℕ := 281474976710656

/-- Checks that every prime factor of `c` is `≤ p`, reading primes `q ≤ p` with `q ∣ c` from the
stream `H` until the cofactor is `≤ p`. Returns `0` on failure, else the rest of the stream `+ 1`. -/
def smoothH (p fuel : ℕ) : ℕ → ℕ → ℕ :=
  Nat.rec (motive := fun _ => ℕ → ℕ → ℕ) (fun _ _ => 0)
    (fun _ ih c H => cond (Nat.ble c p) (Nat.add H 1)
      (cond (Nat.ble (Nat.mod H W) p && Nat.blt 0 (Nat.mod H W) &&
          Nat.beq (Nat.mod c (Nat.mod H W)) 0 && isPrimeC (Nat.mod H W))
        (ih (Nat.div c (Nat.mod H W)) (Nat.div H W)) 0)) fuel

theorem smoothH_succ (p f c H : ℕ) : smoothH p (f + 1) c H =
    cond (Nat.ble c p) (Nat.add H 1)
      (cond (Nat.ble (Nat.mod H W) p && Nat.blt 0 (Nat.mod H W) &&
          Nat.beq (Nat.mod c (Nat.mod H W)) 0 && isPrimeC (Nat.mod H W))
        (smoothH p f (Nat.div c (Nat.mod H W)) (Nat.div H W)) 0) := rfl

theorem smoothH_spec (p : ℕ) : ∀ fuel c H, 1 ≤ c → smoothH p fuel c H ≠ 0 →
    ∀ r, r.Prime → r ∣ c → r ≤ p := by
  intro fuel
  induction fuel with
  | zero => intro c H _ h; exact absurd rfl h
  | succ f ih =>
    intro c H hc hne r hr hrc
    rw [smoothH_succ] at hne
    cases h1 : Nat.ble c p with
    | true =>
      have : c ≤ p := by simpa using h1
      exact (Nat.le_of_dvd (by omega) hrc).trans this
    | false =>
      rw [h1, Bool.cond_false] at hne
      generalize hq : Nat.mod H W = q at hne
      cases h2 : (Nat.ble q p && Nat.blt 0 q && Nat.beq (Nat.mod c q) 0 && isPrimeC q) with
      | false => rw [h2, Bool.cond_false] at hne; exact absurd rfl hne
      | true =>
        rw [h2, Bool.cond_true] at hne
        simp only [Bool.and_eq_true, Nat.ble_eq, Nat.blt_eq, Nat.beq_eq] at h2
        obtain ⟨⟨⟨hqp, hq0⟩, hqc⟩, hqprime⟩ := h2
        have hqP := isPrimeC_sound hqprime
        have hdvd : q ∣ c := Nat.dvd_of_mod_eq_zero hqc
        have hcq : 1 ≤ Nat.div c q := by
          show 1 ≤ c / q
          exact (Nat.le_div_iff_mul_le hq0).2 (by simpa using Nat.le_of_dvd (by omega) hdvd)
        rw [← Nat.mul_div_cancel' hdvd] at hrc
        rcases (Nat.Prime.dvd_mul hr).1 hrc with h | h
        · exact (Nat.le_of_dvd hq0 h).trans hqp
        · exact ih (Nat.div c q) (Nat.div H W) hcq hne r hr h

/-- If `p` is a prime factor of `x` and `x / p` is `p`-smooth, then `p` is the gpf of `x`. -/
theorem maxPrimeFac_eq_of {x p : ℕ} (hx : 1 ≤ x) (hp : p.Prime) (hpx : p ∣ x)
    (hs : ∀ r, r.Prime → r ∣ x / p → r ≤ p) : x.maxPrimeFac = p := by
  apply le_antisymm
  · have h1 : 1 < x := lt_of_lt_of_le hp.one_lt (Nat.le_of_dvd (by omega) hpx)
    refine (Nat.maxPrimeFac_le_iff h1).2 fun r hr hrx => ?_
    rw [← Nat.mul_div_cancel' hpx] at hrx
    rcases (Nat.Prime.dvd_mul hr).1 hrx with h | h
    · exact Nat.le_of_dvd hp.pos h
    · exact hs r hr h
  · exact Nat.le_maxPrimeFac (by omega) hp hpx

/-- Continue after a verified step (`r` is the smoothness result). -/
def contH (ih : ℕ → ℕ → ℕ) (x p r : ℕ) : ℕ :=
  cond (Nat.beq r 0) 0 (ih (Nat.add (Nat.add x (Nat.div x p)) 1) (Nat.sub r 1))

/-- One verified step with claimed gpf `p`. -/
def stepH (ih : ℕ → ℕ → ℕ) (x p H : ℕ) : ℕ :=
  cond (Nat.blt 0 p && Nat.beq (Nat.mod x p) 0 && isPrimeC p)
    (contH ih x p (smoothH p 64 (Nat.div x p) H)) 0

/-- Run the orbit of `x` until it exceeds `X`, verifying each step against the certificate `H`.
Returns the first exit, or `0` on failure. -/
def runH (X fuel : ℕ) : ℕ → ℕ → ℕ :=
  Nat.rec (motive := fun _ => ℕ → ℕ → ℕ) (fun _ _ => 0)
    (fun _ ih x H => cond (Nat.blt X x) x (stepH ih x (Nat.mod H W) (Nat.div H W))) fuel

theorem runH_succ (X f x H : ℕ) : runH X (f + 1) x H =
    cond (Nat.blt X x) x (stepH (runH X f) x (Nat.mod H W) (Nat.div H W)) := rfl

theorem runH_spec (X : ℕ) : ∀ fuel x H, 1 ≤ x → runH X fuel x H ≠ 0 →
    ExitAt X x (runH X fuel x H) := by
  intro fuel
  induction fuel with
  | zero => intro x H _ h; exact absurd rfl h
  | succ f ih =>
    intro x H hx hne
    rw [runH_succ] at hne ⊢
    cases h1 : Nat.blt X x with
    | true =>
      rw [Bool.cond_true]
      exact ExitAt.self (by simpa using h1)
    | false =>
      have hxX : x ≤ X := Nat.le_of_not_lt fun hc => by
        have : Nat.blt X x = true := by rw [Nat.blt_eq]; exact hc
        rw [this] at h1
        exact Bool.noConfusion h1
      rw [h1, Bool.cond_false] at hne
      rw [Bool.cond_false]
      generalize Nat.mod H W = p at hne ⊢
      generalize Nat.div H W = H' at hne ⊢
      unfold stepH at hne ⊢
      cases h2 : (Nat.blt 0 p && Nat.beq (Nat.mod x p) 0 && isPrimeC p) with
      | false => simp only [h2, Bool.cond_false] at hne; exact absurd rfl hne
      | true =>
        simp only [h2, Bool.cond_true] at hne ⊢
        simp only [Bool.and_eq_true, Nat.blt_eq, Nat.beq_eq] at h2
        obtain ⟨⟨hp0, hpx⟩, hpprime⟩ := h2
        have hpP := isPrimeC_sound hpprime
        have hdvd : p ∣ x := Nat.dvd_of_mod_eq_zero hpx
        unfold contH at hne ⊢
        generalize hr : smoothH p 64 (Nat.div x p) H' = r at hne ⊢
        cases h3 : Nat.beq r 0 with
        | true => simp only [h3, Bool.cond_true] at hne; exact absurd rfl hne
        | false =>
          simp only [h3, Bool.cond_false] at hne ⊢
          have hr0 : r ≠ 0 := fun h0 => by
            rw [h0] at h3
            exact Bool.noConfusion h3
          have hcp : 1 ≤ x / p :=
            (Nat.le_div_iff_mul_le hp0).2 (by simpa using Nat.le_of_dvd (by omega) hdvd)
          have hsm := smoothH_spec p 64 (Nat.div x p) H' hcp (hr ▸ hr0)
          have hgpf : x.maxPrimeFac = p := maxPrimeFac_eq_of hx hpP hdvd hsm
          have hstep : Nat.add (Nat.add x (Nat.div x p)) 1 = step x := by
            rw [step_eq hx, hgpf]
            rfl
          rw [hstep] at hne ⊢
          exact ExitAt.of_step hxX (ih (step x) (Nat.sub r 1) (one_le_step x) hne)

/-- Convenience form for the segment theorems. -/
theorem exitAt_of_runH {X fuel x H e : ℕ} (hx : 1 ≤ x) (h : runH X fuel x H = e) (he : e ≠ 0) :
    ExitAt X x e :=
  h ▸ runH_spec X fuel x H hx (h ▸ he)

end OMA.A269304
