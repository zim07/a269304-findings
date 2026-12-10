import A269304.Separation
import A269304.Vendor.Lucas

/-!
# Certificate-checking orbit runner with Lucas primality certificates

`runL` is `runH` with a stronger primality check, so that cutoffs up to about `2.8·10^14` (the digit
base `W = 2^48`) are practical:

* `q < (2^17+1)^2 ≈ 1.7·10^10`: one `gcd` with `(2^k)!` for the first level `k ≤ 17` whose bound exceeds `q`
  (`smallP`, as in `isPrimeC`);
* larger `q`: a Lucas certificate read from the stream (`a`, the number `m` of prime factors of `q - 1`,
  then `m` entries `(r, e)`, each followed by the certificate of `r`), checked by Mathlib's
  `lucasCheck` / `prime_of_lucasCheck` (kernel-efficient `powMod`).

Stream per orbit term `x ≤ X`: `p`, cert(`p`), then primes `q ≤ p` dividing out `x / p` (each followed by
cert(`q`)) until the cofactor is `≤ p`.
-/

namespace OMA.A269304

open OMA.S_oeis_a269304 Mathlib.Tactic.Primality

/-- Levels for the factorial test, up to `(2^17+1)^2`. -/
def levelsS : List ℕ := [0, 1, 3, 5, 9, 10, 11, 12, 13, 14, 15, 16, 17]

/-- Factorial-gcd primality test for `q < (2^17+1)^2`. -/
def smallP (q : ℕ) : Bool := levelsS.any (fun k => lv k q)

theorem smallP_sound {q : ℕ} (h : smallP q = true) : q.Prime := by
  obtain ⟨k, -, hk⟩ := List.any_eq_true.1 h
  exact lv_sound hk

/-- Bound below which `smallP` is used. -/
def BIG : ℕ := 17180131329

/-- One factor entry: given the certificate result `r` for the prime `q`, continue reading. -/
def readF1 (ih : List (ℕ × ℕ) → ℕ → List (ℕ × ℕ) × ℕ) (acc : List (ℕ × ℕ)) (q e r : ℕ) :
    List (ℕ × ℕ) × ℕ :=
  cond (Nat.beq r 0) (acc, 0) (ih ((q, e) :: acc) (Nat.sub r 1))

/-- Read `m` factor entries `(q, e)`, each followed by the certificate of `q` (checked by `cp`).
Returns the list and the rest of the stream `+ 1` (`0` on failure). -/
def readF (cp : ℕ → ℕ → ℕ) (m : ℕ) : List (ℕ × ℕ) → ℕ → List (ℕ × ℕ) × ℕ :=
  Nat.rec (motive := fun _ => List (ℕ × ℕ) → ℕ → List (ℕ × ℕ) × ℕ)
    (fun acc H => (acc, Nat.add H 1))
    (fun _ ih acc H => readF1 ih acc (Nat.mod H W) (Nat.mod (Nat.div H W) W)
      (cp (Nat.mod H W) (Nat.div (Nat.div H W) W))) m

theorem readF_zero (cp : ℕ → ℕ → ℕ) (acc : List (ℕ × ℕ)) (H : ℕ) :
    readF cp 0 acc H = (acc, H + 1) := rfl

theorem readF_succ (cp : ℕ → ℕ → ℕ) (m : ℕ) (acc : List (ℕ × ℕ)) (H : ℕ) :
    readF cp (m + 1) acc H = readF1 (readF cp m) acc (Nat.mod H W) (Nat.mod (Nat.div H W) W)
      (cp (Nat.mod H W) (Nat.div (Nat.div H W) W)) := rfl

theorem readF_spec (cp : ℕ → ℕ → ℕ) (hcp : ∀ q H, cp q H ≠ 0 → q.Prime) :
    ∀ m acc H, (∀ f ∈ acc, f.1.Prime) → (readF cp m acc H).2 ≠ 0 →
      ∀ f ∈ (readF cp m acc H).1, f.1.Prime := by
  intro m
  induction m with
  | zero => intro acc H hacc _; rw [readF_zero]; exact hacc
  | succ m ih =>
    intro acc H hacc hne
    rw [readF_succ] at hne ⊢
    unfold readF1 at hne ⊢
    generalize hr : cp (Nat.mod H W) (Nat.div (Nat.div H W) W) = r at hne ⊢
    cases h : Nat.beq r 0 with
    | true => simp only [h, Bool.cond_true] at hne; exact absurd rfl hne
    | false =>
      simp only [h, Bool.cond_false] at hne ⊢
      have hr0 : r ≠ 0 := fun h0 => by rw [h0] at h; exact Bool.noConfusion h
      have hq : (Nat.mod H W).Prime := hcp _ _ (hr ▸ hr0)
      refine ih _ _ ?_ hne
      intro f hf
      rcases List.mem_cons.1 hf with rfl | hf
      · exact hq
      · exact hacc f hf

/-- Finish a Lucas certificate for `q` with base `a`. -/
def lucasFin (q a : ℕ) (pr : List (ℕ × ℕ) × ℕ) : ℕ :=
  cond (Nat.beq pr.2 0) 0 (cond (lucasCheck q a pr.1) pr.2 0)

/-- Certified primality of `q` from the stream `H`: returns the rest of the stream `+ 1`, or `0`. -/
def certP (fuel : ℕ) : ℕ → ℕ → ℕ :=
  Nat.rec (motive := fun _ => ℕ → ℕ → ℕ) (fun _ _ => 0)
    (fun _ ih q H => cond (Nat.blt q BIG) (cond (smallP q) (Nat.add H 1) 0)
      (lucasFin q (Nat.mod H W) (readF ih (Nat.mod (Nat.div H W) W) [] (Nat.div (Nat.div H W) W))))
    fuel

theorem certP_succ (f q H : ℕ) : certP (f + 1) q H =
    cond (Nat.blt q BIG) (cond (smallP q) (Nat.add H 1) 0)
      (lucasFin q (Nat.mod H W) (readF (certP f) (Nat.mod (Nat.div H W) W) []
        (Nat.div (Nat.div H W) W))) := rfl

theorem certP_spec : ∀ fuel q H, certP fuel q H ≠ 0 → q.Prime := by
  intro fuel
  induction fuel with
  | zero => intro q H h; exact absurd rfl h
  | succ f ih =>
    intro q H hne
    rw [certP_succ] at hne
    cases h1 : Nat.blt q BIG with
    | true =>
      simp only [h1, Bool.cond_true] at hne
      cases h2 : smallP q with
      | true => exact smallP_sound h2
      | false => simp only [h2, Bool.cond_false] at hne; exact absurd rfl hne
    | false =>
      simp only [h1, Bool.cond_false] at hne
      unfold lucasFin at hne
      generalize hpr : readF (certP f) (Nat.mod (Nat.div H W) W) [] (Nat.div (Nat.div H W) W) = pr
        at hne
      cases h2 : Nat.beq pr.2 0 with
      | true => simp only [h2, Bool.cond_true] at hne; exact absurd rfl hne
      | false =>
        simp only [h2, Bool.cond_false] at hne
        cases h3 : lucasCheck q (Nat.mod H W) pr.1 with
        | false => simp only [h3, Bool.cond_false] at hne; exact absurd rfl hne
        | true =>
          have h20 : pr.2 ≠ 0 := fun h0 => by rw [h0] at h2; exact Bool.noConfusion h2
          have hall := readF_spec (certP f) ih _ [] _ (by simp) (hpr ▸ h20)
          rw [hpr] at hall
          exact prime_of_lucasCheck hall h3

/-- Fuel for nested Lucas certificates. -/
def CF : ℕ := 48

/-- After reading the claimed prime `q` and its certificate result `r`, continue the smoothness check. -/
def smoothL1 (ih : ℕ → ℕ → ℕ) (c p q r : ℕ) : ℕ :=
  cond (Nat.ble q p && Nat.blt 0 q && Nat.beq (Nat.mod c q) 0 && !(Nat.beq r 0))
    (ih (Nat.div c q) (Nat.sub r 1)) 0

/-- As `smoothH`, with stream primality certificates. -/
def smoothL (p fuel : ℕ) : ℕ → ℕ → ℕ :=
  Nat.rec (motive := fun _ => ℕ → ℕ → ℕ) (fun _ _ => 0)
    (fun _ ih c H => cond (Nat.ble c p) (Nat.add H 1)
      (smoothL1 ih c p (Nat.mod H W) (certP CF (Nat.mod H W) (Nat.div H W)))) fuel

theorem smoothL_succ (p f c H : ℕ) : smoothL p (f + 1) c H =
    cond (Nat.ble c p) (Nat.add H 1)
      (smoothL1 (smoothL p f) c p (Nat.mod H W) (certP CF (Nat.mod H W) (Nat.div H W))) := rfl

theorem smoothL_spec (p : ℕ) : ∀ fuel c H, 1 ≤ c → smoothL p fuel c H ≠ 0 →
    ∀ r, r.Prime → r ∣ c → r ≤ p := by
  intro fuel
  induction fuel with
  | zero => intro c H _ h; exact absurd rfl h
  | succ f ih =>
    intro c H hc hne r hr hrc
    rw [smoothL_succ] at hne
    cases h1 : Nat.ble c p with
    | true =>
      have : c ≤ p := by simpa using h1
      exact (Nat.le_of_dvd (by omega) hrc).trans this
    | false =>
      simp only [h1, Bool.cond_false] at hne
      unfold smoothL1 at hne
      generalize hq : Nat.mod H W = q at hne
      generalize hcr : certP CF q (Nat.div H W) = cr at hne
      cases h2 : (Nat.ble q p && Nat.blt 0 q && Nat.beq (Nat.mod c q) 0 && !(Nat.beq cr 0)) with
      | false => simp only [h2, Bool.cond_false] at hne; exact absurd rfl hne
      | true =>
        simp only [h2, Bool.cond_true] at hne
        simp only [Bool.and_eq_true, Nat.ble_eq, Nat.blt_eq, Nat.beq_eq,
          Bool.not_eq_eq_eq_not, Bool.not_true] at h2
        obtain ⟨⟨⟨hqp, hq0⟩, hqc⟩, hcr0⟩ := h2
        have hcr0' : cr ≠ 0 := fun h0 => by rw [h0] at hcr0; exact Bool.noConfusion hcr0
        have hqP : q.Prime := certP_spec CF q (Nat.div H W) (hcr ▸ hcr0')
        have hdvd : q ∣ c := Nat.dvd_of_mod_eq_zero hqc
        have hcq : 1 ≤ Nat.div c q := by
          show 1 ≤ c / q
          exact (Nat.le_div_iff_mul_le hq0).2 (by simpa using Nat.le_of_dvd (by omega) hdvd)
        rw [← Nat.mul_div_cancel' hdvd] at hrc
        rcases (Nat.Prime.dvd_mul hr).1 hrc with h | h
        · exact (Nat.le_of_dvd hq0 h).trans hqp
        · exact ih (Nat.div c q) (Nat.sub cr 1) hcq hne r hr h

/-- One verified step: `p` claimed gpf, `r` its certificate result. -/
def stepL (ih : ℕ → ℕ → ℕ) (x p r : ℕ) : ℕ :=
  cond (Nat.blt 0 p && Nat.beq (Nat.mod x p) 0 && !(Nat.beq r 0))
    (contH ih x p (smoothL p 64 (Nat.div x p) (Nat.sub r 1))) 0

/-- Run the orbit of `x` until it exceeds `X`, verifying the certificate stream `H`. -/
def runL (X fuel : ℕ) : ℕ → ℕ → ℕ :=
  Nat.rec (motive := fun _ => ℕ → ℕ → ℕ) (fun _ _ => 0)
    (fun _ ih x H => cond (Nat.blt X x) x
      (stepL ih x (Nat.mod H W) (certP CF (Nat.mod H W) (Nat.div H W)))) fuel

theorem runL_succ (X f x H : ℕ) : runL X (f + 1) x H =
    cond (Nat.blt X x) x
      (stepL (runL X f) x (Nat.mod H W) (certP CF (Nat.mod H W) (Nat.div H W))) := rfl

theorem runL_spec (X : ℕ) : ∀ fuel x H, 1 ≤ x → runL X fuel x H ≠ 0 →
    ExitAt X x (runL X fuel x H) := by
  intro fuel
  induction fuel with
  | zero => intro x H _ h; exact absurd rfl h
  | succ f ih =>
    intro x H hx hne
    rw [runL_succ] at hne ⊢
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
      generalize hp : Nat.mod H W = p at hne ⊢
      generalize hcr : certP CF p (Nat.div H W) = cr at hne ⊢
      unfold stepL at hne ⊢
      cases h2 : (Nat.blt 0 p && Nat.beq (Nat.mod x p) 0 && !(Nat.beq cr 0)) with
      | false => simp only [h2, Bool.cond_false] at hne; exact absurd rfl hne
      | true =>
        simp only [h2, Bool.cond_true] at hne ⊢
        simp only [Bool.and_eq_true, Nat.blt_eq, Nat.beq_eq,
          Bool.not_eq_eq_eq_not, Bool.not_true] at h2
        obtain ⟨⟨hp0, hpx⟩, hcr0⟩ := h2
        have hcr0' : cr ≠ 0 := fun h0 => by rw [h0] at hcr0; exact Bool.noConfusion hcr0
        have hpP : p.Prime := certP_spec CF p (Nat.div H W) (hcr ▸ hcr0')
        have hdvd : p ∣ x := Nat.dvd_of_mod_eq_zero hpx
        unfold contH at hne ⊢
        generalize hr : smoothL p 64 (Nat.div x p) (Nat.sub cr 1) = r at hne ⊢
        cases h3 : Nat.beq r 0 with
        | true => simp only [h3, Bool.cond_true] at hne; exact absurd rfl hne
        | false =>
          simp only [h3, Bool.cond_false] at hne ⊢
          have hr0 : r ≠ 0 := fun h0 => by
            rw [h0] at h3
            exact Bool.noConfusion h3
          have hcp : 1 ≤ x / p :=
            (Nat.le_div_iff_mul_le hp0).2 (by simpa using Nat.le_of_dvd (by omega) hdvd)
          have hsm := smoothL_spec p 64 (Nat.div x p) (Nat.sub cr 1) hcp (hr ▸ hr0)
          have hgpf : x.maxPrimeFac = p := maxPrimeFac_eq_of hx hpP hdvd hsm
          have hstep : Nat.add (Nat.add x (Nat.div x p)) 1 = step x := by
            rw [step_eq hx, hgpf]
            rfl
          rw [hstep] at hne ⊢
          exact ExitAt.of_step hxX (ih (step x) (Nat.sub r 1) (one_le_step x) hne)

/-- Convenience form for the segment theorems. -/
theorem exitAt_of_runL {X fuel x H e : ℕ} (hx : 1 ≤ x) (h : runL X fuel x H = e) (he : e ≠ 0) :
    ExitAt X x e :=
  h ▸ runL_spec X fuel x H hx (h ▸ he)

end OMA.A269304
