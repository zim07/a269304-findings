// ana.c lag exclmask   (lag: 0 none, 1 all NF*NF lag pairs, 2 only diagonal (prev f, cur f); compile -DNF=35 for feature set 2)
// ana.c lag exclmask out_prefix file1 file2 ...   (each file = one "family", records from feat2)
// Pass 1: histograms per family and half for
//   tables 0..NF-1            : single features (cell = value)
//   tables NF..NF+NP-1        : same-term pairs f1<f2 (cell = v1*32+v2)
//   tables NF+NP..NF+NP+NF*NF : lag pairs (previous term's f1, current f2)   [only if lag = 1]
//   written to out_prefix.hist (int32 [T][2][F][1024], header: NF F T).
// Pass 2: naive-Bayes, train on one half, test on the other (both directions).
//   NB1 = single features; NB2 = lag-joint features (prev f, cur f) [only if lag].
//   Features whose bit is set in exclmask are left out of everything NB (e.g. orbit-history features for controls).
//   Prints pairwise balanced accuracy per term and per block of BLK consecutive test terms (summed log-likelihood).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifndef NF
#define NF 27
#endif
#define NREC (NF + 1)
#define NP (NF * (NF - 1) / 2)
#define MAXF 9
#define BLK 1000
static int F, lag, T;
static long excl;
static int *H; // [T][2][F][1024]
static inline int lagt(int i, int j) { return NF + NP + (lag == 1 ? i * NF + j : i); }
static inline int *cellp(int t, int h, int f) { return H + (((long)t * 2 + h) * F + f) * 1024; }
static int pa[NP], pb[NP];
static char *fn[MAXF];

static void pass1(void) {
  unsigned char buf[NREC * 4096], prev[NREC];
  for (int f = 0; f < F; f++) {
    FILE *in = fopen(fn[f], "rb"); if (!in) { perror(fn[f]); exit(1); }
    int have = 0; size_t n; long cnt[2] = {0, 0};
    while ((n = fread(buf, NREC, 4096, in)) > 0) {
      for (size_t r = 0; r < n; r++) {
        unsigned char *b = buf + NREC * r; int h = b[0]; cnt[h]++;
        for (int i = 0; i < NF; i++) cellp(i, h, f)[b[1 + i]]++;
        for (int k = 0; k < NP; k++) cellp(NF + k, h, f)[b[1 + pa[k]] * 32 + b[1 + pb[k]]]++;
        if (lag == 1 && have)
          for (int i = 0; i < NF; i++) for (int j = 0; j < NF; j++) cellp(lagt(i, j), h, f)[prev[1 + i] * 32 + b[1 + j]]++;
        if (lag == 2 && have)
          for (int i = 0; i < NF; i++) cellp(lagt(i, i), h, f)[prev[1 + i] * 32 + b[1 + i]]++;
        memcpy(prev, b, NREC); have = 1;
      }
    }
    fclose(in);
    fprintf(stderr, "%s: H1 %ld H2 %ld\n", fn[f], cnt[0], cnt[1]);
    printf("N %d %s %ld %ld\n", f, fn[f], cnt[0], cnt[1]);
  }
}

// log-likelihood tables from half h. kind 1: singles (32 cells); kind 2: lag-joint (prev i, cur i) (1024 cells)
static double *L; // [F][NF][1024]
static void train(int h, int kind) {
  int K = kind == 1 ? 32 : 1024; double a = 0.5;
  for (int f = 0; f < F; f++) for (int i = 0; i < NF; i++) {
    int *c = kind == 1 ? cellp(i, h, f) : cellp(lagt(i, i), h, f);
    double tot = 0; for (int v = 0; v < K; v++) tot += c[v];
    for (int v = 0; v < K; v++) L[((long)f * NF + i) * 1024 + v] = log((c[v] + a) / (tot + a * K));
  }
}
static void test(int h, int kind, const char *label) {
  double acc[MAXF][MAXF] = {{0}}, bacc[MAXF][MAXF] = {{0}}; long nt[MAXF] = {0}, nbk[MAXF] = {0};
  unsigned char buf[NREC * 4096], prev[NREC];
  for (int f = 0; f < F; f++) {
    FILE *in = fopen(fn[f], "rb"); int have = 0; size_t n; double bs[MAXF] = {0}; int inb = 0;
    while ((n = fread(buf, NREC, 4096, in)) > 0) {
      for (size_t r = 0; r < n; r++) {
        unsigned char *b = buf + NREC * r;
        if (b[0] == h && (kind == 1 || have)) {
          double ll[MAXF];
          for (int g = 0; g < F; g++) {
            double s = 0; const double *Lg = L + (long)g * NF * 1024;
            for (int i = 0; i < NF; i++) if (!(excl >> i & 1)) {
              int v = kind == 1 ? b[1 + i] : prev[1 + i] * 32 + b[1 + i];
              s += Lg[i * 1024 + v];
            }
            ll[g] = s;
          }
          for (int g = 0; g < F; g++) if (g != f) {
            acc[f][g] += ll[f] > ll[g] ? 1.0 : (ll[f] == ll[g] ? 0.5 : 0.0);
            bs[g] += ll[f] - ll[g];
          }
          nt[f]++;
          if (++inb == BLK) { for (int g = 0; g < F; g++) if (g != f) { bacc[f][g] += bs[g] > 0 ? 1.0 : (bs[g] == 0 ? 0.5 : 0); bs[g] = 0; } nbk[f]++; inb = 0; }
        }
        memcpy(prev, b, NREC); have = 1;
      }
    }
    fclose(in);
  }
  printf("NB %s train H%d test H%d  (pairwise balanced accuracy: per term | per block of %d)\n", label, 2 - h, h + 1, BLK);
  for (int f = 0; f < F; f++) for (int g = f + 1; g < F; g++)
    printf("  %d-%d  term %.5f  block %.4f  (terms %ld/%ld, blocks %ld/%ld)\n", f, g,
           0.5 * (acc[f][g] / nt[f] + acc[g][f] / nt[g]), 0.5 * (bacc[f][g] / nbk[f] + bacc[g][f] / nbk[g]), nt[f], nt[g], nbk[f], nbk[g]);
}

int main(int argc, char **argv) {
  lag = atoi(argv[1]); excl = strtol(argv[2], 0, 0); char *pre = argv[3]; F = argc - 4;
  for (int f = 0; f < F; f++) fn[f] = argv[4 + f];
  int k = 0; for (int i = 0; i < NF; i++) for (int j = i + 1; j < NF; j++) { pa[k] = i; pb[k] = j; k++; }
  T = NF + NP + (lag == 1 ? NF * NF : lag == 2 ? NF : 0);
  H = calloc((size_t)T * 2 * F * 1024, sizeof(int)); L = malloc(sizeof(double) * F * NF * 1024);
  pass1();
  char path[512]; snprintf(path, sizeof path, "%s.hist", pre);
  FILE *o = fopen(path, "wb"); int hdr[3] = {NF, F, T}; fwrite(hdr, sizeof(int), 3, o); fwrite(H, sizeof(int), (size_t)T * 2 * F * 1024, o); fclose(o);
  for (int h = 0; h < 2; h++) { train(1 - h, 1); test(h, 1, "NB1-singles"); }
  if (lag) for (int h = 0; h < 2; h++) { train(1 - h, 2); test(h, 2, "NB2-lagjoint"); }
  return 0;
}
