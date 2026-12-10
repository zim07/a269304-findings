#!/usr/bin/env python3
"""robust.py B file1 file2 ... : autocorrelation-robust z for every single-feature cell.
For each family and half, the terms are cut into consecutive blocks of B terms; the cell frequency of each block is
one observation. z_rob(family a, cell) = (mean_a - mean_others) / sqrt(se_a^2 + se_others^2), se from the spread of
block means (others = blocks of the other families pooled). Prints the largest |z_rob| per half, replication
(same cell and family with |z_rob| >= 3 in both halves, same sign), and corr(z_rob H1, z_rob H2).
--sub h: use only half h (0 = H1, 1 = H2), split by term count into first/second half (adjacent sub-windows).
Extra cells (pairs/lag) can be given as  --cell i,v[,j,w[,lag]]  (feature i value v, and feature j value w; lag=1:
feature i taken from the previous term)."""
import sys, math
NF = 27; NREC = NF + 1
NAMES = ["typ", "Om(x)", "om(x)", "logp/logx", "Om(c)", "om(c)", "maxexp", "q2rel", "v2(x-1)", "v3(x-1)",
         "v2(x+1)", "v3(x+1)", "lgpf(x-1)", "lgpf(x+1)", "om(x-1)", "om(x+1)", "Om(x-1)", "Om(x+1)", "primerun",
         "gap", "lgpf(p+1)", "lgpf(p-1)", "om(p+1)", "log2d(x)", "log2d(x-1)", "indeg", "2log10c"]
args = sys.argv[1:]; B = int(args.pop(0)); cells = []; files = []; SUB = -1
while args:
    a = args.pop(0)
    if a == "--cell": cells.append(tuple(int(s) for s in args.pop(0).split(",")))
    elif a == "--sub": SUB = int(args.pop(0))
    elif a == "--names": NAMES = open(args.pop(0)).read().split(); NF = len(NAMES); NREC = NF + 1
    else: files.append(a)
F = len(files)

def blocks_of(col, lo, hi):
    return [col[s:s + B] for s in range(lo, hi - B + 1, B)]

def zrob(fr):  # fr[f] = list of block frequencies
    out = []
    for a in range(F):
        A = fr[a]; O = [v for g in range(F) if g != a for v in fr[g]]
        if len(A) < 3 or len(O) < 3: out.append(float("nan")); continue
        ma = sum(A) / len(A); mo = sum(O) / len(O)
        va = sum((v - ma) ** 2 for v in A) / (len(A) - 1) / len(A)
        vo = sum((v - mo) ** 2 for v in O) / (len(O) - 1) / len(O)
        out.append((ma - mo) / math.sqrt(va + vo) if va + vo > 0 else float("nan"))
        if mo >= 0.01: DL.append(4 * math.sqrt(va + vo) / mo)
    return out
DL = []

# one family file in memory at a time (< 100 MB): block frequencies per (half, feature, value) and extra cells
FR = []   # FR[f][h][(i, v)] = list of block frequencies
CF = []   # CF[f][h][cell] = list of block frequencies
for fn in files:
    d = open(fn, "rb").read(); n = len(d) // NREC
    hb = d[0::NREC]; s = hb.find(1); s = s if s >= 0 else n
    if SUB >= 0:   # use only half SUB, cut into its first and second half by term count (the two "halves" become these)
        lo_, hi_ = (0, s) if SUB == 0 else (s, n)
        d = d[lo_ * NREC: hi_ * NREC]; n = hi_ - lo_; s = n // 2
    fr = [dict(), dict()]; cf = [dict(), dict()]
    for i in range(NF):
        col = d[1 + i::NREC]; vals = set(col[:300000]) | set(col[-300000:])
        for h, (lo, hi) in enumerate(((0, s), (s, n))):
            bl = blocks_of(col, lo, hi)
            for v in vals: fr[h][(i, v)] = [b.count(v) / B for b in bl]
    for c in cells:
        i, v = c[0], c[1]; ci = d[1 + i::NREC]
        for h, (lo, hi) in enumerate(((0, s), (s, n))):
            if len(c) == 2: ind = bytes(1 if t == v else 0 for t in ci[lo:hi])
            else:
                j, w = c[2], c[3]; lg = c[4] if len(c) > 4 else 0; cj = d[1 + j::NREC]
                if lg: ind = bytes(1 if (t > 0 and ci[t - 1] == v and cj[t] == w) else 0 for t in range(lo, hi))
                else: ind = bytes(1 if (a == v and b == w) else 0 for a, b in zip(ci[lo:hi], cj[lo:hi]))
            cf[h][c] = [b.count(1) / B for b in blocks_of(ind, 0, len(ind))]
    del d
    FR.append(fr); CF.append(cf)
Z = [dict(), dict()]
for h in range(2):
    keys = set().union(*[set(FR[f][h]) for f in range(F)])
    for k in keys:
        fr = [FR[f][h].get(k, []) for f in range(F)]
        if any(len(x) == 0 for x in fr): continue
        if sum(sum(x) for x in fr) * B < 200: continue
        for a, z in enumerate(zrob(fr)):
            if z == z: Z[h][(k[0], k[1], a)] = z
for h in range(2):
    top = sorted(Z[h].items(), key=lambda kv: -abs(kv[1]))[:6]
    print(f"H{h+1}: single-feature cells {len(Z[h])}, max |z_rob| top:",
          ", ".join(f"{NAMES[i]}={v} fam{a}: {z:.2f}" for (i, v, a), z in top))
common = [k for k in Z[0] if k in Z[1]]
x = [Z[0][k] for k in common]; y = [Z[1][k] for k in common]
mx, my = sum(x) / len(x), sum(y) / len(y)
r = sum((a - mx) * (b - my) for a, b in zip(x, y)) / math.sqrt(sum((a - mx) ** 2 for a in x) * sum((b - my) ** 2 for b in y))
rep = [k for k in common if abs(Z[0][k]) >= 3 and abs(Z[1][k]) >= 3 and Z[0][k] * Z[1][k] > 0]
print(f"replication: {len(common)} cells, corr(z_rob H1, z_rob H2) = {r:.4f}; |z_rob|>=3 in both halves same sign: {len(rep)}")
for k in rep: print(f"   {NAMES[k[0]]}={k[1]} family {k[2]}: {Z[0][k]:.2f} / {Z[1][k]:.2f}")
if DL:
    DL.sort(); print(f"detection limit (4 robust SE, relative to cell frequency, cells with freq >= 1%): median {DL[len(DL)//2]:.4f}, 90th pct {DL[int(0.9*len(DL))]:.4f}")
# permutation test: corr(z_rob H1 of family a, z_rob H2 of family pi(a)) over all permutations pi of the families
import itertools
cells_ = sorted(set((k[0], k[1]) for k in common))
cells_ = [c for c in cells_ if all((c[0], c[1], a) in Z[0] and (c[0], c[1], a) in Z[1] for a in range(F))]
def corr_perm(pi):
    x = [Z[0][(c[0], c[1], a)] for c in cells_ for a in range(F)]
    y = [Z[1][(c[0], c[1], pi[a])] for c in cells_ for a in range(F)]
    mx, my = sum(x) / len(x), sum(y) / len(y)
    return sum((a - mx) * (b - my) for a, b in zip(x, y)) / math.sqrt(sum((a - mx) ** 2 for a in x) * sum((b - my) ** 2 for b in y))
if F > 2 and cells_:
    contrib = sorted(((Z[0][(c[0], c[1], a)] * Z[1][(c[0], c[1], a)], c, a) for c in cells_ for a in range(F)), reverse=True)
    tot = sum(v for v, _, _ in contrib)
    print(f"sum z1*z2 (identity) = {tot:.1f}; top contributions: " + ", ".join(f"{NAMES[c[0]]}={c[1]} fam{a}: {v:.1f}" for v, c, a in contrib[:8]))
    byfam = [sum(v for v, _, a in contrib if a == f) for f in range(F)]
    byfeat = {}
    for v, c, a in contrib: byfeat[NAMES[c[0]]] = byfeat.get(NAMES[c[0]], 0) + v
    print("   by family: " + " ".join(f"{v:.1f}" for v in byfam))
    print("   by feature (top 6): " + ", ".join(f"{k}: {v:.1f}" for k, v in sorted(byfeat.items(), key=lambda kv: -kv[1])[:6]))
    ident = corr_perm(tuple(range(F)))
    perms = list(itertools.permutations(range(F)))
    vals = [corr_perm(p) for p in perms]
    rank = sum(1 for v in vals if v >= ident)
    print(f"permutation test ({len(cells_)} cells x {F} families): corr identity = {ident:.4f}; rank {rank} of {len(perms)} "
          f"permutations (p = {rank/len(perms):.3f}); permutation corr mean {sum(vals)/len(vals):.4f}, max {max(vals):.4f}")
for c in cells:
    for h in range(2):
        fr = [CF[f][h][c] for f in range(F)]
        zs = zrob(fr)
        print(f"cell {c} H{h+1}: freq per family " + " ".join(f"{sum(x)/len(x):.5f}" for x in fr) + "  z_rob " + " ".join(f"{z:.2f}" for z in zs))
