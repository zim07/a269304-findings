#!/usr/bin/env python3
"""strong.py PREFIX : list cells with expected >= 30 and o/e >= 2 or <= 0.5 (per family, per half)."""
import sys, array, struct
exec(open("stats.py").read().split("def wh")[0].split("raw = open")[0])  # NAMES
pre = sys.argv[1]; raw = open(pre + ".hist", "rb").read(); NF, F, T = struct.unpack("3i", raw[:12])
H = array.array("i"); H.frombytes(raw[12:]); del raw
NP = NF * (NF - 1) // 2
tabs = [NAMES[i] for i in range(NF)] + [NAMES[i] + "&" + NAMES[j] for i in range(NF) for j in range(i + 1, NF)]
tabs += (["prev " + NAMES[i] + ">" + NAMES[i] for i in range(NF)] if T == NF + NP + NF else ["prev " + NAMES[i] + ">" + NAMES[j] for i in range(NF) for j in range(NF)])
for t in range(T):
    for h in range(2):
        base = (t * 2 + h) * F * 1024; rows = [H[base + f * 1024: base + (f + 1) * 1024] for f in range(F)]
        n = [sum(r) for r in rows]; N = sum(n)
        if N == 0: continue
        for c in range(1024):
            C = sum(r[c] for r in rows)
            if C == 0: continue
            for f in range(F):
                e = n[f] * C / N; o = rows[f][c]
                if e >= 30 and (o >= 2 * e or o <= 0.5 * e):
                    print(f"H{h+1} {tabs[t]} cell {c if t < NF else (c // 32, c % 32)} family {f}: o {o} e {e:.1f}  (all families: {[r[c] for r in rows]})")
