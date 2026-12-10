// feat2.c start lo hi mode seed out.bin [K] [split]   (split = boundary between half 0 and half 1, default 1e16)
// Walk the orbit of `start` (step(n) = n + n/gpf(n) + 1). For every orbit term x in [lo, hi] write one record
// of NREC bytes: byte 0 = half (0: x < 1e16, 1: x >= 1e16), bytes 1..NF = categorical features.
// mode 0: features of the orbit term x itself.
// mode 1: control R1: features of z = x + 6k, k uniform in [-1e6, 1e6] (random number, same class mod 6, same height).
// mode 3: control R3: features of step^K(r) for random r slightly below x (a term of a random orbit), K = argv[7] (default 10).
// Compile with -DFSET=2 for feature set 2 (residues of prime factors, Legendre symbols; see FSET block).
// mode 2: control R2: features of z = step(r), r = x + k, k uniform in [-1e6, 1e6] (random step-image, same height).
// For controls the orbit-history features (prime run, gap since last prime) are set to 0.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../compute/fac.h"

#ifndef FSET
#define FSET 1
#endif
#if FSET == 1
#define NF 27
#else
#define NF 35
#endif
#define NREC (NF + 1)

typedef struct { int k; u64 p[64]; int e[64]; } fz;

static void collect(u64 n, u64 *ps, int *np) {
  if (n == 1) return;
  if (isprime(n)) { ps[(*np)++] = n; return; }
  u64 d = rho(n); collect(d, ps, np); collect(n / d, ps, np);
}
static int cmpu(const void *a, const void *b) { u64 x = *(const u64 *)a, y = *(const u64 *)b; return x < y ? -1 : x > y; }
// full factorisation, primes ascending
static void factor(u64 n, fz *f) {
  f->k = 0;
  for (unsigned i = 0; i < sizeof(smallp) / sizeof(smallp[0]); i++) {
    u64 p = smallp[i]; if (p * p > n) break;
    if (n % p == 0) { int e = 0; do { n /= p; e++; } while (n % p == 0); f->p[f->k] = p; f->e[f->k] = e; f->k++; }
  }
  if (n == 1) return;
  if (n < 994009ULL) { f->p[f->k] = n; f->e[f->k] = 1; f->k++; return; }
  u64 ps[64]; int np = 0; collect(n, ps, &np); qsort(ps, np, sizeof(u64), cmpu);
  for (int i = 0; i < np; i++) {
    if (f->k > 0 && f->p[f->k - 1] == ps[i]) f->e[f->k - 1]++; else { f->p[f->k] = ps[i]; f->e[f->k] = 1; f->k++; }
  }
}
static int bigO(const fz *f) { int s = 0; for (int i = 0; i < f->k; i++) s += f->e[i]; return s; }
static int vp(const fz *f, u64 p) { for (int i = 0; i < f->k; i++) if (f->p[i] == p) return f->e[i]; return 0; }
static double ndiv(const fz *f) { double d = 1; for (int i = 0; i < f->k; i++) d *= f->e[i] + 1; return d; }
static int cap(int v, int m) { return v > m ? m : (v < 0 ? 0 : v); }

// number of preimages of x: n = c*p, p prime, gpf(c) <= p, x - 1 = c*(p+1). fm = factorisation of x-1.
static int indeg_count;
static u64 xm1_g;
static void divrec(const fz *fm, int i, u64 d, int *rem) {
  if (i == fm->k) {
    // c = (x-1)/d; gpf(c) = largest prime whose remaining exponent rem > 0
    if (d < 3) return;
    u64 gc = 1; for (int j = fm->k - 1; j >= 0; j--) if (rem[j] > 0) { gc = fm->p[j]; break; }
    u64 p = d - 1; if (gc > p) return;
    if (isprime(p)) indeg_count++;
    return;
  }
  u64 dd = d;
  for (int e = 0; e <= fm->e[i]; e++) {
    rem[i] = fm->e[i] - e; divrec(fm, i + 1, dd, rem);
    if (e < fm->e[i]) dd *= fm->p[i];
  }
}
static int indeg(const fz *fm) { int rem[64]; indeg_count = 0; divrec(fm, 0, 1, rem); return indeg_count; }

static int prun = 0, pgap = 0;
static void features(u64 x, int hist, unsigned char *b) {
  fz fx, fm, fpl, fp1, fq1;
  factor(x, &fx);
  u64 p = fx.p[fx.k - 1], c = x / p;
  int Om = bigO(&fx), om = fx.k, ep = fx.e[fx.k - 1];
  int isp = (Om == 1);
  int typ;
  if (isp) typ = 0; else if (c == 3) typ = 1; else if (p == 3) typ = 2; else if (Om == 2) typ = 3; else typ = 4;
  double lx = log((double)x), lp = log((double)p);
  int maxe = 0; for (int i = 0; i < fx.k; i++) if (fx.e[i] > maxe) maxe = fx.e[i];
  int q2rel;
  if (c == 1) q2rel = 0;
  else { u64 gc = ep > 1 ? p : fx.p[fx.k - 2]; q2rel = gc == p ? 11 : 1 + cap((int)(10 * log((double)gc) / lp), 9); }
  factor(x - 1, &fm); factor(x + 1, &fpl);
  factor(p + 1, &fp1); factor(p - 1, &fq1);
  u64 gm = fm.p[fm.k - 1], gpl = fpl.p[fpl.k - 1];
  u64 g1 = fp1.p[fp1.k - 1], gq = fq1.k ? fq1.p[fq1.k - 1] : 1;
  if (hist) { if (isp) { prun++; pgap = 0; } else { prun = 0; pgap++; } }
  int f[NF > 27 ? NF : 27];
  f[0] = typ;
  f[1] = cap(Om, 12);
  f[2] = cap(om, 8);
  f[3] = cap((int)(20 * lp / lx), 20);
  f[4] = cap(Om - 1, 12);
  f[5] = cap(om - (ep == 1 ? 1 : 0), 8);
  f[6] = cap(maxe, 5);
  f[7] = q2rel;
  f[8] = cap(vp(&fm, 2), 15);
  f[9] = cap(vp(&fm, 3), 10);
  f[10] = cap(vp(&fpl, 2), 15);
  f[11] = cap(vp(&fpl, 3), 10);
  f[12] = cap((int)(20 * log((double)gm) / lx), 20);
  f[13] = cap((int)(20 * log((double)gpl) / lx), 20);
  f[14] = cap(fm.k, 12);
  f[15] = cap(fpl.k, 12);
  f[16] = cap(bigO(&fm), 20);
  f[17] = cap(bigO(&fpl), 20);
  f[18] = hist ? cap(prun, 10) : 0;
  f[19] = hist ? cap(pgap, 31) : 0;
  f[20] = cap((int)(10 * log((double)g1) / lp), 10);
  f[21] = gq > 1 ? cap((int)(10 * log((double)gq) / lp), 10) : 0;
  f[22] = cap(fp1.k, 10);
  f[23] = cap((int)log2(ndiv(&fx)), 16);
  f[24] = cap((int)log2(ndiv(&fm)), 20);
  f[25] = cap(indeg(&fm), 10);
  f[26] = c > 1 ? cap((int)(2 * log10((double)c)), 31) : 0;
#if FSET == 2
  {
    static const int pm[17] = {3, 4, 5, 7, 8, 9, 11, 13, 16, 17, 19, 23, 24, 25, 27, 29, 31};
    int g[NF];
    for (int i = 0; i < 17; i++) g[i] = (int)(p % pm[i]);
    u64 gc = c == 1 ? 0 : (ep > 1 ? p : fx.p[fx.k - 2]);
    static const int cm[5] = {3, 4, 5, 8, 12};
    for (int i = 0; i < 5; i++) g[17 + i] = gc ? (int)(gc % cm[i]) : 31;
    g[22] = (int)(gm % 3); g[23] = (int)(gm % 4); g[24] = (int)(gm % 5);
    g[25] = (int)(gpl % 3); g[26] = (int)(gpl % 4); g[27] = (int)(gpl % 5);
    g[28] = cap(vp(&fp1, 2), 15); g[29] = cap(vp(&fq1, 2), 15); g[30] = cap(vp(&fp1, 3), 10); g[31] = cap(vp(&fq1, 3), 10);
    u64 sp = fx.p[0];
    g[32] = isp ? 6 : sp == 3 ? 0 : sp == 5 ? 1 : sp == 7 ? 2 : sp < 100 ? 3 : sp < 10000 ? 4 : 5;
    // Legendre symbols (c | p) and (c+1 | p)  [step(x) = c(p+1)+1 == c+1 mod p]; value 0,1 = residue, 2 = non-residue
    if (p > 2) {
      u64 l1 = c % p == 0 ? 0 : powmod(c % p, (p - 1) / 2, p), l2 = (c + 1) % p == 0 ? 0 : powmod((c + 1) % p, (p - 1) / 2, p);
      g[33] = l1 == 0 ? 0 : l1 == 1 ? 1 : 2; g[34] = l2 == 0 ? 0 : l2 == 1 ? 1 : 2;
    } else { g[33] = g[34] = 3; }
    for (int i = 0; i < NF; i++) f[i] = g[i];
  }
#endif
  for (int i = 0; i < NF; i++) b[i + 1] = (unsigned char)f[i];
}

static u64 rs; static int K = 10; static double SPLIT = 1e16;
static u64 rnd(void) { u64 z = (rs += 0x9e3779b97f4a7c15ULL); z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL; z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL; return z ^ (z >> 31); }

int main(int argc, char **argv) {
  if (argc < 7) { fprintf(stderr, "usage: feat2 start lo hi mode seed out.bin\n"); return 1; }
  u64 x = strtoull(argv[1], 0, 10); double lo = strtod(argv[2], 0), hi = strtod(argv[3], 0);
  int mode = atoi(argv[4]); rs = strtoull(argv[5], 0, 10); if (argc > 7) K = atoi(argv[7]); if (argc > 8) SPLIT = strtod(argv[8], 0);
  FILE *out = fopen(argv[6], "wb"); if (!out) { perror("open"); return 1; }
  static unsigned char buf[NREC * 4096]; int nb = 0; long n = 0;
  while ((double)x <= hi) {
    u64 y = step(x);
    if ((double)x < lo && mode == 0) { if (isprime(x)) { prun++; pgap = 0; } else { prun = 0; pgap++; } }
    if ((double)x >= lo) {
      unsigned char *b = buf + NREC * nb;
      b[0] = (double)x >= SPLIT ? 1 : 0;
      if (mode == 0) features(x, 1, b);
      else {
        u64 z;
        if (mode == 1) { long long k = (long long)(rnd() % 2000001ULL) - 1000000; z = (u64)((long long)x + 6 * k); }
        else if (mode == 2) { long long k = (long long)(rnd() % 2000001ULL) - 1000000; z = step((u64)((long long)x + k)); }
        else { // mode 3: random orbit term: step^K(r), r = x * (1 - u/50), u uniform [0,1)  (lands near x)
          u64 r = (u64)((double)x * (1.0 - (double)(rnd() >> 11) / 9007199254740992.0 / 50.0)) ;
          for (int i = 0; i < K; i++) r = step(r);
          z = r;
        }
        features(z, 0, b);
      }
      if (++nb == 4096) { fwrite(buf, NREC, nb, out); nb = 0; }
      n++;
    }
    x = y;
  }
  if (nb) fwrite(buf, NREC, nb, out);
  fclose(out);
  fprintf(stderr, "records %ld\n", n);
  return 0;
}
