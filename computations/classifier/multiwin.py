#!/usr/bin/env python3
"""multiwin.py B : persistence test of family-specific deviations across 5 disjoint height windows (feature set 1).
Windows: H3 = [1e14,1e15) (data/h3_*.bin, half 0), H1a/H1b = first/second half (by term count) of [1e15,1e16),
H2a/H2b = same for [1e16,1e17] (data/m0_*.bin). For every window, single-feature cell and family: robust z (block
frequencies, blocks of B terms, family vs pooled others). Statistic for family a: S_a = sum over window pairs w<w'
and cells of z_w[a] * z_w'[a] (positive if family a deviates the same way in different windows).
Null: family labels permuted independently in every window (10000 random draws). Prints S_a, its p-value, and the
p-value of S = sum_a S_a and of max_a S_a."""
import sys, math, random
NF = 27; NREC = NF + 1
FAMS = ["1", "336798560", "99979167389", "99986238743", "99987938086", "99989261175", "99999498488"]
B = int(sys.argv[1]) if len(sys.argv) > 1 else 20000
F = len(FAMS); W = 5

def blocks(col, lo, hi): return [col[s:s + B] for s in range(lo, hi - B + 1, B)]

FR = [[None] * W for _ in range(F)]  # FR[f][w] = {(i,v): [block freqs]}
for f, a in enumerate(FAMS):
    for path, wins in ((f"data/h3_{a}.bin", "h3"), (f"data/m0_{a}.bin", "m0")):
        d = open(path, "rb").read(); n = len(d) // NREC
        hb = d[0::NREC]; s = hb.find(1); s = s if s >= 0 else n
        rng = [(0, s)] if wins == "h3" else [(0, s // 2), (s // 2, s), (s, s + (n - s) // 2), (s + (n - s) // 2, n)]
        for k, (lo, hi) in enumerate(rng):
            w = 0 if wins == "h3" else 1 + k
            fr = {}
            for i in range(NF):
                col = d[1 + i::NREC]; bl = blocks(col, lo, hi); vals = set(col[lo:lo + 200000])
                for v in vals: fr[(i, v)] = [b.count(v) / B for b in bl]
            FR[f][w] = fr
        del d
    print(f"family {a} loaded", file=sys.stderr)

def zrob(fr):
    out = []
    for a in range(F):
        A = fr[a]; O = [v for g in range(F) if g != a for v in fr[g]]
        ma = sum(A) / len(A); mo = sum(O) / len(O)
        va = sum((v - ma) ** 2 for v in A) / (len(A) - 1) / len(A); vo = sum((v - mo) ** 2 for v in O) / (len(O) - 1) / len(O)
        out.append((ma - mo) / math.sqrt(va + vo) if va + vo > 0 else None)
    return out

Z = [dict() for _ in range(W)]  # Z[w][(i,v)] = list of F z-values
for w in range(W):
    keys = set.intersection(*[set(FR[f][w]) for f in range(F)])
    for k in keys:
        fr = [FR[f][w][k] for f in range(F)]
        if sum(sum(x) for x in fr) * B < 200: continue
        z = zrob(fr)
        if all(v is not None for v in z): Z[w][k] = z
cells = sorted(set.intersection(*[set(Z[w]) for w in range(W)]))
print(f"windows {W}, families {F}, common single-feature cells {len(cells)}, block size {B}")
for w in range(W):
    print(f"  window {['H3','H1a','H1b','H2a','H2b'][w]}: blocks/family ~{len(next(iter(FR[0][w].values())))}, "
          f"max |z_rob| {max(abs(v) for k in cells for v in Z[w][k]):.2f}")
M = {}
for w in range(W):
    for u in range(w + 1, W):
        m = [[0.0] * F for _ in range(F)]
        for k in cells:
            za, zb = Z[w][k], Z[u][k]
            for a in range(F):
                for b in range(F): m[a][b] += za[a] * zb[b]
        M[(w, u)] = m
def stat(perms):
    S = [0.0] * F
    for (w, u), m in M.items():
        pw, pu = perms[w], perms[u]
        for a in range(F): S[a] += m[pw[a]][pu[a]]
    return S
ident = [list(range(F))] * W
S0 = stat(ident)
random.seed(1); R = 10000
cnt_a = [0] * F; cnt_tot = 0; cnt_max = 0
null_vals = []
for _ in range(R):
    perms = [random.sample(range(F), F) for _ in range(W)]
    S = stat(perms)
    for a in range(F):
        if S[a] >= S0[a]: cnt_a[a] += 1
    if sum(S) >= sum(S0): cnt_tot += 1
    if max(S) >= max(S0): cnt_max += 1
    null_vals.append(sum(S))
sd = math.sqrt(sum(v * v for v in null_vals) / R)
print("per family S_a (identity) and permutation p:")
for a in range(F): print(f"  {FAMS[a]:>12s}: S = {S0[a]:8.1f}   p = {cnt_a[a] / R:.4f}")
print(f"total S = {sum(S0):.1f} (null sd {sd:.1f}), p = {cnt_tot / R:.4f};  max_a S_a = {max(S0):.1f}, p = {cnt_max / R:.4f}")
for (w, u), m in M.items():
    print(f"  pair {['H3','H1a','H1b','H2a','H2b'][w]}-{['H3','H1a','H1b','H2a','H2b'][u]}: diag " + " ".join(f"{m[a][a]:.0f}" for a in range(F)))
# --- confirmatory test on the fresh window H3 (family 2 was flagged from H1/H2 before H3 was computed):
# T_a = sum_c z_H3[c, a] * (sum of z over the 4 sub-windows of H1, H2)[c, a]; exact null: all 7! permutations of H3 labels.
import itertools
ref = {k: [sum(Z[w][k][a] for w in range(1, W)) for a in range(F)] for k in cells}
MT = [[sum(Z[0][k][b] * ref[k][a] for k in cells) for b in range(F)] for a in range(F)]
T0 = [MT[a][a] for a in range(F)]
perms = list(itertools.permutations(range(F)))
print("H3 confirmatory test (z_H3 vs summed z of H1a,H1b,H2a,H2b), exact permutation p per family:")
for a in range(F):
    p = sum(1 for pi in perms if MT[a][pi[a]] >= T0[a]) / len(perms)
    print(f"  {FAMS[a]:>12s}: T = {T0[a]:8.1f}  p = {p:.4f}")
# Stouffer-combined z over the 5 windows, top cells
NAMES = ["typ", "Om(x)", "om(x)", "logp/logx", "Om(c)", "om(c)", "maxexp", "q2rel", "v2(x-1)", "v3(x-1)",
         "v2(x+1)", "v3(x+1)", "lgpf(x-1)", "lgpf(x+1)", "om(x-1)", "om(x+1)", "Om(x-1)", "Om(x+1)", "primerun",
         "gap", "lgpf(p+1)", "lgpf(p-1)", "om(p+1)", "log2d(x)", "log2d(x-1)", "indeg", "2log10c"]
st = sorted(((sum(Z[w][k][a] for w in range(W)) / math.sqrt(W), k, a) for k in cells for a in range(F)), key=lambda r: -abs(r[0]))
print(f"Stouffer z over 5 windows ({len(st)} cell-family values): top 12")
for zc, k, a in st[:12]:
    print(f"  {NAMES[k[0]]}={k[1]} family {FAMS[a]}: Stouffer {zc:.2f}  per window " + " ".join(f"{Z[w][k][a]:.2f}" for w in range(W)))
f2 = sorted(((sum(Z[w][k][2] for w in range(W)) / math.sqrt(W), k) for k in cells), key=lambda r: -abs(r[0]))
print("family 99979167389, top 10 Stouffer cells: " + "; ".join(f"{NAMES[k[0]]}={k[1]} {zc:.2f}" for zc, k in f2[:10]))
