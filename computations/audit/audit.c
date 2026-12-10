// audit.c: exact-semantics checks for the open oeis-a269304 steps.
// gpf(n) := max 1 (n.primeFactors.sup id)  (so gpf 0 = gpf 1 = 1)
// step(n) := n + n / gpf(n) + 1            (truncating ℕ division; step 0 = 1)
// Build: gcc -O2 -o audit audit.c
// Modes:
//   ./audit selftest
//   ./audit trap LO HI              trap-type steps (R1.H1, R1.H1.R1.H1, R1.H1.R1.H2, R1.H1.R1.H1.R1.H1/H2) for starts in [LO,HI]
//   ./audit small M BOUND           merge-type steps (R1.H2, R3.H1, R3.H2, R4.H1, R4.H2) for n <= M, orbits followed to BOUND
//   ./audit witness BOUND           core-instance witnesses
//   ./audit meet A B BOUND          first common orbit value of A and B (two-pointer), with indices
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef unsigned long long u64;
typedef __uint128_t u128;

static u64 mulmod(u64 a, u64 b, u64 m) { return (u64)((u128)a * b % m); }
static u64 powmod(u64 a, u64 e, u64 m) { u64 r = 1 % m; a %= m; while (e) { if (e & 1) r = mulmod(r, a, m); a = mulmod(a, a, m); e >>= 1; } return r; }
static int is_prime(u64 n) {
  if (n < 2) return 0;
  static const u64 sp[] = {2,3,5,7,11,13,17,19,23,29,31,37};
  for (int i = 0; i < 12; i++) { if (n % sp[i] == 0) return n == sp[i]; }
  u64 d = n - 1; int s = 0; while (!(d & 1)) { d >>= 1; s++; }
  for (int i = 0; i < 12; i++) {
    u64 x = powmod(sp[i], d, n);
    if (x == 1 || x == n - 1) continue;
    int ok = 0;
    for (int r = 1; r < s; r++) { x = mulmod(x, x, n); if (x == n - 1) { ok = 1; break; } }
    if (!ok) return 0;
  }
  return 1;
}
static u64 gcd64(u64 a, u64 b) { while (b) { u64 t = a % b; a = b; b = t; } return a; }
static u64 rho(u64 n) { // returns a nontrivial factor of composite odd n
  if (n % 2 == 0) return 2;
  for (u64 c = 1;; c++) {
    u64 y = 2, x, g = 1, q = 1, ys = 2; u64 r = 1, m = 128;
    do {
      x = y;
      for (u64 i = 0; i < r; i++) y = (mulmod(y, y, n) + c) % n;
      u64 k = 0;
      do {
        ys = y;
        for (u64 i = 0; i < m && i < r - k; i++) { y = (mulmod(y, y, n) + c) % n; q = mulmod(q, x > y ? x - y : y - x, n); }
        g = gcd64(q, n); k += m;
      } while (k < r && g == 1);
      r <<= 1;
    } while (g == 1);
    if (g == n) { do { ys = (mulmod(ys, ys, n) + c) % n; g = gcd64(x > ys ? x - ys : ys - x, n); } while (g == 1); }
    if (g != n) return g;
  }
}
static u64 maxpf_big(u64 n) { // largest prime factor of n > 1 with no factor < 1000
  if (n == 1) return 1;
  if (is_prime(n)) return n;
  u64 f = rho(n);
  u64 a = maxpf_big(f), b = maxpf_big(n / f);
  return a > b ? a : b;
}
static int smallp[200]; static int nsmall = 0;
static void init_small(void) { for (int p = 2; p < 1000; p++) { int ok = 1; for (int d = 2; d * d <= p; d++) if (p % d == 0) { ok = 0; break; } if (ok) smallp[nsmall++] = p; } }
// exact Lean gpf
static u64 gpf(u64 n) {
  if (n < 2) return 1;
  u64 best = 1;
  for (int i = 0; i < nsmall; i++) {
    u64 p = smallp[i];
    if (p * p > n) break;
    if (n % p == 0) { best = p; while (n % p == 0) n /= p; }
  }
  if (n > 1) { u64 b = (n < 1000000 || is_prime(n)) ? n : maxpf_big(n); if (n < 1000000) b = n; if (b > best) best = b; }
  return best;
}
// note: if after trial division by primes p with p*p<=n the remainder n<10^6 and >1, it is prime.
static u64 step(u64 n) { return n + n / gpf(n) + 1; }
static int core(u64 x) { return x >= 7 && (x % 6 == 1 || x % 6 == 3); }

// ---------------- trap mode ----------------
#define CAP 200
static void trap(u64 lo, u64 hi) {
  u64 cnt1 = 0, max1 = 0, arg1 = 0, nf1 = 0; u64 hist1[CAP + 2]; memset(hist1, 0, sizeof hist1);
  u64 cnt2 = 0, max2 = 0, arg2 = 0, nf2 = 0; u64 hist2[CAP + 2]; memset(hist2, 0, sizeof hist2);
  u64 cnt3 = 0, max3 = 0, arg3 = 0, nf3 = 0;
  u64 cntA = 0, maxA = 0, argA = 0, cntB = 0, maxB = 0, argB = 0; u64 firstA[5] = {0}, firstB[5] = {0};
  for (u64 n = lo; n <= hi; n++) {
    int m6 = n % 6 == 5, m12 = n % 12 == 11;
    if (!m6) continue; // n%12==11 implies n%6==5
    // orbit x[0..], gpf g[0..]
    u64 x[CAP + 2], g[CAP + 2]; int len = 0;
    x[0] = n; g[0] = gpf(n); len = 1;
#define EXT(i) while (len <= (i)) { x[len] = x[len-1] + x[len-1] / g[len-1] + 1; if (x[len] < x[len-1] || x[len] > (1ULL<<62)) { fprintf(stderr,"overflow n=%llu\n",n); exit(2);} g[len] = gpf(x[len]); len++; }
    // R1.H1: least i with 7<=x_i and x_i%6 in {1,3}
    { int i, found = 0; for (i = 0; i <= CAP; i++) { EXT(i); if (x[i] >= 7 && (x[i] % 6 == 1 || x[i] % 6 == 3)) { found = 1; break; } }
      cnt1++; if (!found) { nf1++; printf("R1.H1 NOTFOUND n=%llu\n", n); } else { hist1[i]++; if ((u64)i > max1) { max1 = i; arg1 = n; } } }
    // R1.H1.R1.H2: y = step n, y%12==5 -> least i with step^[i] y %6 != 5
    { EXT(1); u64 y = x[1];
      if (y % 12 == 5) { int i, found = 0; for (i = 0; i <= CAP; i++) { EXT(i + 1); if (x[i + 1] % 6 != 5) { found = 1; break; } }
        cnt3++; if (!found) { nf3++; printf("R1.H1.R1.H2 NOTFOUND y=%llu (pre n=%llu)\n", y, n); } else if ((u64)i > max3) { max3 = i; arg3 = y; } } }
    if (m12) {
      // R1.H1.R1.H1: least i with gpf(x_i)%12 != 1
      int i, found = 0; for (i = 0; i <= CAP; i++) { EXT(i); if (g[i] % 12 != 1) { found = 1; break; } }
      cnt2++; if (!found) { nf2++; printf("R1.H1.R1.H1 NOTFOUND n=%llu\n", n); } else { hist2[i]++; if ((u64)i > max2) { max2 = i; arg2 = n; } }
      // R1.H1.R1.H1.R1.H1/H2 antecedents: p%12==1, q%12==1, p<q; split on (n/p).Prime
      EXT(1);
      u64 p = g[0], q = g[1];
      if (p % 12 == 1 && q % 12 == 1 && p < q) {
        int pr = is_prime(n / p);
        if (pr) { if (cntA < 5) firstA[cntA] = n; cntA++; if (found && (u64)i > maxA) { maxA = i; argA = n; } if (!found) printf("R1.H1.R1.H1.R1.H1 NOTFOUND n=%llu\n", n); }
        else { if (cntB < 5) firstB[cntB] = n; cntB++; if (found && (u64)i > maxB) { maxB = i; argB = n; } if (!found) printf("R1.H1.R1.H1.R1.H2 NOTFOUND n=%llu\n", n); }
      }
    }
  }
  printf("RANGE %llu %llu\n", lo, hi);
  printf("R1.H1: starts=%llu notfound=%llu max_i=%llu at n=%llu\n", cnt1, nf1, max1, arg1);
  printf("R1.H1 hist:"); for (int i = 0; i <= CAP; i++) if (hist1[i]) printf(" %d:%llu", i, hist1[i]); printf("\n");
  printf("R1.H1.R1.H1: starts=%llu notfound=%llu max_i=%llu at n=%llu\n", cnt2, nf2, max2, arg2);
  printf("R1.H1.R1.H1 hist:"); for (int i = 0; i <= CAP; i++) if (hist2[i]) printf(" %d:%llu", i, hist2[i]); printf("\n");
  printf("R1.H1.R1.H2: y's(with pre n in range)=%llu notfound=%llu max_i=%llu at y=%llu\n", cnt3, nf3, max3, arg3);
  printf("R1.H1.R1.H1.R1.H1 (prime cofactor): antecedent-satisfying n=%llu max_i=%llu at n=%llu first:", cntA, maxA, argA);
  for (int i = 0; i < 5 && i < (int)cntA; i++) printf(" %llu", firstA[i]); printf("\n");
  printf("R1.H1.R1.H1.R1.H2 (composite cofactor): antecedent-satisfying n=%llu max_i=%llu at n=%llu first:", cntB, maxB, argB);
  for (int i = 0; i < 5 && i < (int)cntB; i++) printf(" %llu", firstB[i]); printf("\n");
}

// ---------------- meeting ----------------
// first common value of orbits of a and b (two-pointer; orbits strictly increase). returns 1 if found <= bound.
static int meet(u64 a, u64 b, u64 bound, u64 *ia, u64 *ib, u64 *v) {
  u64 i = 0, j = 0;
  while (a != b) {
    if (a < b) { a = step(a); i++; } else { b = step(b); j++; }
    if (a > bound && b > bound) return 0;
  }
  *ia = i; *ib = j; *v = a; return 1;
}

// hash set of u64 (family of 1)
static u64 *H; static u64 HM;
static void hinit(int lg) { HM = (1ULL << lg) - 1; H = calloc(HM + 1, 8); if (!H) { perror("calloc"); exit(1); } }
static int hhas(u64 k) { u64 h = (k * 0x9E3779B97F4A7C15ULL) & HM; while (H[h]) { if (H[h] == k) return 1; h = (h + 1) & HM; } return 0; }
static u64 hn = 0;
static void hadd(u64 k) { u64 h = (k * 0x9E3779B97F4A7C15ULL) & HM; while (H[h]) { if (H[h] == k) return; h = (h + 1) & HM; } H[h] = k; hn++; if (hn > HM / 2) { fprintf(stderr, "hash full\n"); exit(3); } }
static u64 walkbuf[4000000];
// does orbit of n meet the (memoized) family of 1, before exceeding bound?
static int meets1(u64 n, u64 bound) {
  u64 len = 0, x = n;
  while (!hhas(x)) { if (x > bound || len >= 4000000) return 0; walkbuf[len++] = x; x = step(x); }
  for (u64 t = 0; t < len; t++) hadd(walkbuf[t]);
  return 1;
}

static void small(u64 M, u64 bound) {
  hinit(26);
  // orbit of 1 up to bound
  u64 x = 1, n1 = 0; while (x <= bound) { hadd(x); n1++; x = step(x); }
  printf("orbit of 1 has %llu terms <= %llu\n", n1, bound);
  // preimage marks for values <= M+1 (all preimages of y are < y)
  unsigned char *hasPre = calloc(M + 2, 1), *hasCorePre = calloc(M + 2, 1);
  for (u64 m = 1; m <= M; m++) { u64 y = step(m); if (y <= M + 1) { hasPre[y] = 1; if (core(m)) hasCorePre[y] = 1; } }
  unsigned char *ok = calloc(M + 2, 1); u64 notmeet = 0;
  for (u64 n = 1; n <= M + 1; n++) { ok[n] = meets1(n, bound); if (!ok[n]) { notmeet++; if (notmeet < 20) printf("does not meet family of 1 within bound: n=%llu\n", n); } }
  printf("starts 1..%llu not meeting 1 within bound: %llu (hash size %llu)\n", M + 1, notmeet, hn);
  // R4: sources
  u64 evS = 0, odS = 0, evNonSrc = 0, evF = 0, odF = 0;
  for (u64 n = 1; n <= M; n++) {
    if (n % 2 == 0 && hasPre[n]) { evNonSrc++; printf("even non-source n=%llu\n", n); }
    if (!hasPre[n]) { if (n % 2 == 0) { evS++; if (!ok[n]) evF++; } else { odS++; if (!ok[n]) odF++; } }
  }
  printf("R4.H1: even sources <= %llu: %llu, without witness: %llu; even non-sources: %llu\n", M, evS, evF, evNonSrc);
  printf("R4.H2: odd sources <= %llu: %llu, without witness: %llu; first odd sources:", M, odS, odF);
  { int c = 0; for (u64 n = 1; n <= M && c < 12; n++) if (!hasPre[n] && n % 2) { printf(" %llu", n); c++; } } printf("\n");
  // R1.H2: core n > 7 with no core preimage
  u64 cs = 0, csF = 0; printf("R1.H2 first core sources:");
  for (u64 n = 8; n <= M; n++) if (core(n) && !hasCorePre[n]) { cs++; if (!ok[n]) csF++; if (cs <= 12) printf(" %llu", n); }
  printf("\nR1.H2: core sources 8..%llu: %llu, without witness m=7: %llu\n", M, cs, csF);
  // R3
  u64 c1 = 0, f1 = 0, c2 = 0, f2 = 0; u64 fst1[6], fst2[6];
  for (u64 m = 4; m <= M; m++) {
    u64 G = gpf(m);
    int hasd = 0; for (u64 d = 1; d * d <= m; d++) if (m % d == 0) { u64 e = m / d; if ((d > G && d >= 1 && is_prime(d - 1)) || (e > G && is_prime(e - 1))) { hasd = 1; break; } }
    if (!hasd) continue;
    if (m % 4 == 0 && (m & (m - 1)) != 0) { if (c1 < 6) fst1[c1] = m; c1++; if (!(ok[m] && ok[m + 1])) f1++; }
    if (m % 4 == 2) {
      int hp = 0; u64 t = m; for (u64 p = 3; p * p <= t; p += 2) if (t % p == 0) { if (p % 4 == 3 && p >= 7) hp = 1; while (t % p == 0) t /= p; }
      if (t > 1 && t % 4 == 3 && t >= 7) hp = 1;
      if (hp) { if (c2 < 6) fst2[c2] = m; c2++; if (!(ok[m] && ok[m + 1])) f2++; }
    }
  }
  printf("R3.H1: antecedent-satisfying m <= %llu: %llu, without witness: %llu; first:", M, c1, f1); for (int i = 0; i < 6 && i < (int)c1; i++) printf(" %llu", fst1[i]); printf("\n");
  printf("R3.H2: antecedent-satisfying m <= %llu: %llu, without witness: %llu; first:", M, c2, f2); for (int i = 0; i < 6 && i < (int)c2; i++) printf(" %llu", fst2[i]); printf("\n");
}

static void factor_print(u64 n) { // print factorization (small n only via trial+rho)
  printf("%llu =", n); u64 t = n; int first = 1;
  for (u64 p = 2; p < 1000 && p * p <= t; p++) { int e = 0; while (t % p == 0) { t /= p; e++; } if (e) { printf("%s %llu^%d", first ? "" : " *", p, e); first = 0; } }
  if (t > 1) { if (is_prime(t)) printf("%s %llu", first ? "" : " *", t); else printf("%s [%llu composite, gpf %llu]", first ? "" : " *", t, maxpf_big(t)); }
  printf("\n");
}
// list preimages m>=1 of y: m=1->3; m>=2: m=p*k, p=gpf(m), (p+1)k+1=y, k p-smooth.
static int count_preimages(u64 y, int print) {
  int c = 0;
  if (y == 3) { c++; if (print) printf("  preimage m=1\n"); }
  if (y < 2) return c;
  u64 N = y - 1;
  for (u64 k = 1; k * k <= N; k++) if (N % k == 0) {
    u64 ks[2] = {k, N / k};
    for (int s = 0; s < (ks[0] == ks[1] ? 1 : 2); s++) {
      u64 kk = ks[s], p = N / kk - 1;
      if (p >= 2 && is_prime(p) && gpf(kk) <= p) { c++; if (print) printf("  preimage m=%llu*%llu=%llu\n", p, kk, p * kk); }
    }
  }
  return c;
}
static void witness(u64 bound) {
  const u64 B = 336798560ULL;
  u64 i, j, v;
  printf("== core pair: 1 vs B=%llu\n", B); factor_print(B);
  printf("gpf(B)=%llu, B%%2=%llu, B%%4=%llu, B%%32=%llu, preimages(m>=1)=%d\n", gpf(B), B % 2, B % 4, B % 32, count_preimages(B, 1));
  if (meet(1, B, bound, &i, &j, &v)) printf("UNEXPECTED: 1 and B meet at %llu (i=%llu j=%llu)\n", v, i, j); else printf("1 and B: no common term <= %llu (expected)\n", bound);
  // R1.H2: first core element of B's orbit
  { u64 x = B, t = 0; while (!core(x)) { x = step(x); t++; } printf("R1.H2: first core element of orbit(B): step^[%llu] B = %llu (mod 6 = %llu)\n", t, x, x % 6); }
  // R4.H1 at B
  printf("R4.H1 at n=B: 1<=B, even, preimages=%d -> instance is exactly 'exists i j, step^[i] B = step^[j] 1'\n", count_preimages(B, 0));
  // R4.H2 at 342995315
  { u64 n = 342995315ULL; printf("== R4.H2 witness n=%llu\n", n); factor_print(n); printf("odd=%llu, preimages(m>=1)=%d\n", n % 2, count_preimages(n, 1)); factor_print(n - 1);
    if (meet(n, B, bound, &i, &j, &v)) printf("n meets B: step^[%llu] n = step^[%llu] B = %llu\n", i, j, v); else printf("n does NOT meet B within bound\n");
    if (meet(n, 1, bound, &i, &j, &v)) printf("n meets 1: step^[%llu] n = step^[%llu] 1 = %llu\n", i, j, v); else printf("n: no common term with orbit of 1 <= %llu\n", bound); }
  // R3.H1 at m=B, d=32
  { u64 m = B; printf("== R3.H1 witness m=%llu d=32\n", m);
    printf("4<=m:%d 4|m:%d pow2:%d 32|m:%d gpf(m)=%llu<32:%d prime(31):%d\n", m >= 4, m % 4 == 0, (m & (m - 1)) == 0, m % 32 == 0, gpf(m), gpf(m) < 32, is_prime(31));
    if (meet(m + 1, 1, bound, &i, &j, &v)) printf("m+1 meets 1: step^[%llu] (m+1) = step^[%llu] 1 = %llu\n", i, j, v); else printf("m+1 does NOT meet 1 within bound\n");
    if (meet(m + 1, B, bound, &i, &j, &v)) printf("m+1 meets B: step^[%llu] (m+1) = step^[%llu] B = %llu\n", i, j, v); else printf("m+1: no common term with orbit of B <= %llu\n", bound); }
  // R3.H2 at m=345851506, d=98
  { u64 m = 345851506ULL; printf("== R3.H2 witness m=%llu d=98\n", m); factor_print(m);
    printf("4<=m:%d m%%4=%llu 98|m:%d gpf(m)=%llu<98:%d prime(97):%d\n", m >= 4, m % 4, m % 98 == 0, gpf(m), gpf(m) < 98, is_prime(97));
    for (u64 p = 7; p <= 97; p++) if (is_prime(p) && m % p == 0 && p % 4 == 3) printf("  prime p=%llu | m, p%%4=3, p>=7\n", p);
    if (meet(m, B, bound, &i, &j, &v)) printf("m meets B: step^[%llu] m = step^[%llu] B = %llu\n", i, j, v); else printf("m: no common term with B <= %llu\n", bound);
    if (meet(m, 1, bound, &i, &j, &v)) printf("m meets 1: step^[%llu] m = step^[%llu] 1 = %llu\n", i, j, v); else printf("m: no common term with 1 <= %llu\n", bound);
    if (meet(m + 1, 1, bound, &i, &j, &v)) printf("m+1 meets 1: step^[%llu] (m+1) = step^[%llu] 1 = %llu\n", i, j, v); else printf("m+1: no common term with 1 <= %llu\n", bound);
    if (meet(m + 1, B, bound, &i, &j, &v)) printf("m+1 meets B: step^[%llu] (m+1) = step^[%llu] B = %llu\n", i, j, v); else printf("m+1: no common term with B <= %llu\n", bound); }
}


// secondary PR hypotheses
static void sec(u64 M, u64 bound) {
  const u64 B = 336798560ULL; u64 i, j, v;
  { u64 x = B, t = 0; while (!(x >= 9 && x % 6 == 3)) { x = step(x); t++; } printf("PR221940 R1.H2.R1.H2: first odd multiple of 3 (>=9) on orbit(B): step^[%llu] B = %llu\n", t, x); }
  { u64 x = B, t = 0; while (!(x >= 7 && x % 6 == 1)) { x = step(x); t++; } printf("first element = 1 mod 6 (>=7) on orbit(B): step^[%llu] B = %llu\n", t, x); }
  { u64 k = 116036679ULL; printf("R5.H1 witness k=%llu odd=%llu\n", k, k % 2);
    if (meet(k, 1, bound, &i, &j, &v)) printf("k meets 1: step^[%llu] k = step^[%llu] 1 = %llu\n", i, j, v); else printf("k does NOT meet 1 within bound\n");
    if (meet(3 * k, B, bound, &i, &j, &v)) printf("3k meets B: step^[%llu] (3k) = step^[%llu] B = %llu\n", i, j, v); else printf("3k does NOT meet B within bound\n"); }
  // R5.H2 direct witness: orbit of odd n hits an odd multiple of 3 below 3n (then k = y/3 < n works with j = 0)
  u64 nodirect = 0, cnt = 0;
  for (u64 n = 5; n <= M; n += 2) { cnt++; u64 x = n; int ok = 0; while (x < 3 * n) { if (x % 3 == 0) { ok = 1; break; } x = step(x); } if (!ok) { nodirect++; if (nodirect <= 10) printf("R5.H2: odd n=%llu has no odd multiple of 3 on its orbit below 3n\n", n); } }
  printf("R5.H2: odd n in [5,%llu]: %llu, without direct witness: %llu (k=1 works anyway when n ~ 1)\n", M, cnt, nodirect);
}

static void selftest(void) {
  // step^[9] 314 = 421, step^[33] 97 = 421 (CLAUDE.md), step 0 = 1, step 1 = 3
  u64 x = 314; for (int i = 0; i < 9; i++) x = step(x); printf("step^[9] 314 = %llu (expect 421)\n", x);
  x = 97; for (int i = 0; i < 33; i++) x = step(x); printf("step^[33] 97 = %llu (expect 421)\n", x);
  printf("step 0 = %llu, step 1 = %llu, step 2 = %llu, gpf 0 = %llu, gpf 1 = %llu\n", step(0), step(1), step(2), gpf(0), gpf(1));
  // cross-check gpf against naive trial division
  for (u64 n = 2; n < 2000000; n++) { u64 t = n, b = 1; for (u64 p = 2; p * p <= t; p++) while (t % p == 0) { b = p; t /= p; } if (t > 1) b = t; if (b != gpf(n)) { printf("gpf mismatch %llu\n", n); exit(1); } }
  // big values: products of two large primes
  u64 a = 1000003ULL, b = 999983ULL; if (gpf(a * b) != a) printf("gpf big mismatch\n");
  if (gpf(a * a * 3) != a) printf("gpf big2 mismatch\n");
  if (gpf(999999937ULL * 999999929ULL) != 999999937ULL) printf("gpf big3 mismatch\n");
  if (gpf(4294967311ULL * 6) != 4294967311ULL) printf("gpf big4 mismatch\n");
  printf("gpf naive cross-check n<2e6 OK\n");
}

int main(int argc, char **argv) {
  init_small();
  if (argc < 2) { fprintf(stderr, "usage\n"); return 1; }
  if (!strcmp(argv[1], "selftest")) selftest();
  else if (!strcmp(argv[1], "trap")) trap(strtoull(argv[2], 0, 10), strtoull(argv[3], 0, 10));
  else if (!strcmp(argv[1], "small")) small(strtoull(argv[2], 0, 10), strtoull(argv[3], 0, 10));
  else if (!strcmp(argv[1], "sec")) sec(strtoull(argv[2], 0, 10), strtoull(argv[3], 0, 10));
  else if (!strcmp(argv[1], "witness")) witness(strtoull(argv[2], 0, 10));
  else if (!strcmp(argv[1], "meet")) { u64 i, j, v; if (meet(strtoull(argv[2], 0, 10), strtoull(argv[3], 0, 10), strtoull(argv[4], 0, 10), &i, &j, &v)) printf("meet at %llu: i=%llu j=%llu\n", v, i, j); else printf("no common term <= bound\n"); }
  return 0;
}
