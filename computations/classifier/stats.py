#!/usr/bin/env python3
"""stats.py PREFIX [exclude_features_csv] : contingency analysis of PREFIX.hist (written by ana.c).
For every table (single feature, same-term pair, lag pair) and half (H1 = [1e15,1e16), H2 = [1e16,1e17]):
  chi-square homogeneity over the F families (cells with min expected >= 5, rest pooled), as Wilson-Hilferty z;
  per-cell two-proportion z, one family vs the pooled others (cells with expected >= 10 in that family);
  forbidden cells (expected >= 30, observed <= 0.1 * expected) and strong cells (o/e >= 2 or <= 0.5, e >= 30).
Replication: per (table, cell, family) z in H1 and H2; count |z| >= 4 in both with the same sign; corr(z1, z2)."""
import sys, math, array, struct
NAMES = ["typ", "Om(x)", "om(x)", "logp/logx", "Om(c)", "om(c)", "maxexp", "q2rel", "v2(x-1)", "v3(x-1)",
         "v2(x+1)", "v3(x+1)", "lgpf(x-1)", "lgpf(x+1)", "om(x-1)", "om(x+1)", "Om(x-1)", "Om(x+1)", "primerun",
         "gap", "lgpf(p+1)", "lgpf(p-1)", "om(p+1)", "log2d(x)", "log2d(x-1)", "indeg", "2log10c"]
pre = sys.argv[1]
excl = set(int(s) for s in sys.argv[2].split(',')) if len(sys.argv) > 2 and sys.argv[2] else set()
import os
raw = open(pre + ".hist", "rb").read()
NF, F, T = struct.unpack("3i", raw[:12])
H = array.array("i"); H.frombytes(raw[12:]); del raw
NP = NF * (NF - 1) // 2
if os.path.exists(pre + ".names"): NAMES = open(pre + ".names").read().split()
tabs = []
for i in range(NF): tabs.append(("S", NAMES[i], (i,)))
for i in range(NF):
    for j in range(i + 1, NF): tabs.append(("P", NAMES[i] + "&" + NAMES[j], (i, j)))
if T == NF + NP + NF:
    for i in range(NF): tabs.append(("L", "prev " + NAMES[i] + ">" + NAMES[i], (i, i)))
else:
    for i in range(NF):
        for j in range(NF): tabs.append(("L", "prev " + NAMES[i] + ">" + NAMES[j], (i, j)))
tabs = tabs[:T]

def wh(chi, df):
    if df <= 0: return 0.0
    k = 2 / (9 * df); return ((chi / df) ** (1 / 3) - (1 - k)) / math.sqrt(k)

def cellname(kind, c):
    return str(c) if kind == "S" else f"({c // 32},{c % 32})"

NAN = float("nan")
zs = [array.array("d", [NAN]) * (T * 1024 * F) for _ in range(2)]
summ = {}  # (kind, h) -> list of (chiz, name)
forb, strong = [[], []], [0, 0]
single_rows = {}
for t, (kind, name, fs) in enumerate(tabs):
    if any(f in excl for f in fs): continue
    for h in range(2):
        base = (t * 2 + h) * F * 1024
        rows = [H[base + f * 1024: base + (f + 1) * 1024] for f in range(F)]
        n = [sum(r) for r in rows]; N = sum(n)
        if N == 0 or min(n) == 0: continue
        tot = [sum(col) for col in zip(*rows)]
        chi = 0.0; k = 0; po = [0] * F; pt = 0; maxz = (0.0, None)
        for c in range(1024):
            C = tot[c]
            if C == 0: continue
            emin = min(n) * C / N
            if emin >= 5:
                k += 1
                for f in range(F):
                    e = n[f] * C / N; chi += (rows[f][c] - e) ** 2 / e
            else:
                pt += C
                for f in range(F): po[f] += rows[f][c]
            for f in range(F):
                o = rows[f][c]; e = n[f] * C / N
                if e >= 30 and o <= 0.1 * e: forb[h].append((name, cellname(kind, c), f, o, round(e, 1)))
                if e >= 30 and (o >= 2 * e or o <= 0.5 * e): strong[h] += 1
                if e >= 10:
                    m = N - n[f]; O = C - o
                    p = C / N; se = math.sqrt(p * (1 - p) * (1 / n[f] + 1 / m))
                    if se > 0:
                        z = (o / n[f] - O / m) / se
                        zs[h][(t * 1024 + c) * F + f] = z
                        if abs(z) > abs(maxz[0]): maxz = (z, (cellname(kind, c), f))
        if pt and min(n) * pt / N >= 5:
            k += 1
            for f in range(F):
                e = n[f] * pt / N; chi += (po[f] - e) ** 2 / e
        df = (F - 1) * (k - 1); cz = wh(chi, df)
        summ.setdefault((kind, h), []).append((cz, name, maxz))
        if kind == "S": single_rows.setdefault(name, [None, None])[h] = (cz, df, maxz)

print(f"file {pre}.hist: families {F}, features {NF}, tables {T}, excluded {sorted(excl)}")
print("\nSingle features: chi-square z (df) and largest cell z [cell, family], H1 | H2")
for name, (a, b) in single_rows.items():
    fmt = lambda r: f"chi z {r[0]:7.2f} (df {r[1]:3d})  max cell z {r[2][0]:7.2f} {r[2][1]}" if r else "-"
    print(f"  {name:12s} {fmt(a)} | {fmt(b)}")
for kind, label in (("S", "singles"), ("P", "same-term pairs"), ("L", "lag pairs")):
    for h in range(2):
        L = summ.get((kind, h))
        if not L: continue
        L.sort(key=lambda r: -r[0])
        mz = max(L, key=lambda r: abs(r[2][0]))
        print(f"{label:16s} H{h+1}: tables {len(L)}, max chi z {L[0][0]:.2f} ({L[0][1]}), "
              f"tables with chi z > 4: {sum(1 for r in L if r[0] > 4)}, max |cell z| {mz[2][0]:.2f} ({mz[1]} {mz[2][1]})")
cnt = [[0, 0, 0, 0.0, 0.0] for _ in range(2)]  # tested, |z|>=4, |z|>=5, max|z|, sum z^2
common = []; rep = []; anti = 0
sx = sy = sxx = syy = sxy = 0.0; nc = 0
s1 = [0.0] * 6; n1 = 0
for idx in range(T * 1024 * F):
    a = zs[0][idx]; b = zs[1][idx]
    for h, z in ((0, a), (1, b)):
        if z == z:
            C = cnt[h]; C[0] += 1; C[4] += z * z
            if abs(z) >= 4: C[1] += 1
            if abs(z) >= 5: C[2] += 1
            if abs(z) > C[3]: C[3] = abs(z)
    if a == a and b == b:
        nc += 1; sx += a; sy += b; sxx += a * a; syy += b * b; sxy += a * b
        if idx // (1024 * F) < NF:
            n1 += 1; s1[0] += a; s1[1] += b; s1[2] += a * a; s1[3] += b * b; s1[4] += a * b
        if abs(a) >= 4 and abs(b) >= 4:
            if a * b > 0: rep.append(idx)
            else: anti += 1
def corr(n, sx, sy, sxx, syy, sxy):
    return (sxy - sx * sy / n) / math.sqrt((sxx - sx * sx / n) * (syy - sy * sy / n))
for h in range(2):
    C = cnt[h]
    if C[0] == 0: continue
    print(f"H{h+1}: cells tested {C[0]}, |z|>=4: {C[1]}, |z|>=5: {C[2]}, max |z| {C[3]:.2f}, rms(z) {math.sqrt(C[4]/C[0]):.3f}")
print(f"replication: cells in both halves {nc}, corr(z_H1, z_H2) = {corr(nc, sx, sy, sxx, syy, sxy):.4f}; "
      f"|z|>=4 in both, same sign: {len(rep)}, opposite sign: {anti}")
if n1: print(f"replication (single-feature cells only): {n1} cells, corr(z_H1, z_H2) = {corr(n1, *s1[:5]):.4f}")
# permutation test over family labels: M[a][b] = sum over cells (all families defined in both halves) of z1[a] * z2[b]
import itertools
if F > 2:
    for kinds in (("S",), ("P",), ("L",), ("S", "P", "L")):
        M = [[0.0] * F for _ in range(F)]; ncell = 0
        for t in range(T):
            if tabs[t][0] not in kinds: continue
            for c in range(1024):
                b0 = (t * 1024 + c) * F
                z1 = zs[0][b0:b0 + F]; z2 = zs[1][b0:b0 + F]
                if any(v != v for v in z1) or any(v != v for v in z2): continue
                ncell += 1
                for a in range(F):
                    za = z1[a]; row = M[a]
                    for b in range(F): row[b] += za * z2[b]
        if ncell == 0: continue
        ident = sum(M[a][a] for a in range(F))
        vals = [sum(M[a][p[a]] for a in range(F)) for p in itertools.permutations(range(F))]
        rank = sum(1 for v in vals if v >= ident)
        print(f"permutation test tables {'+'.join(kinds)}: {ncell} cells x {F} fam; sum z1*z2 identity {ident:.1f}, "
              f"rank {rank}/{len(vals)} (p = {rank/len(vals):.3f}); perm mean {sum(vals)/len(vals):.1f}, max {max(vals):.1f}; "
              f"diag by family " + " ".join(f"{M[a][a]:.0f}" for a in range(F)))
for idx in sorted(rep, key=lambda i: -min(abs(zs[0][i]), abs(zs[1][i])))[:15]:
    f = idx % F; c = (idx // F) % 1024; t = idx // (1024 * F); kind, name, _ = tabs[t]
    print(f"   rep: {name} cell {cellname(kind, c)} family {f}: z {zs[0][idx]:.2f} / {zs[1][idx]:.2f}")
for h in range(2):
    print(f"H{h+1}: forbidden cells (e>=30, o<=0.1e): {len(forb[h])}; strong cells (o/e>=2 or <=0.5, e>=30): {strong[h]}")
    for fc in forb[h][:10]: print("   ", fc)
