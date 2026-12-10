#!/usr/bin/env python3
"""nbsum.py FILE_nb.txt : summary of the pairwise NB accuracies: mean, sd, max per block (null sd ~ binomial)."""
import sys, re, math
cur = None; R = {}
for line in open(sys.argv[1]):
    if line.startswith("NB "): cur = line.split("(")[0].strip(); R[cur] = []
    m = re.match(r"\s+(\d+)-(\d+)\s+term ([\d.]+)\s+block ([\d.]+)\s+\(terms (\d+)/(\d+), blocks (\d+)/(\d+)\)", line)
    if m and cur: R[cur].append((int(m[1]), int(m[2]), float(m[3]), float(m[4]), int(m[5]), int(m[6]), int(m[7]), int(m[8])))
for k, L in R.items():
    if not L: continue
    t = [r[2] for r in L]; b = [r[3] for r in L]
    nt = sum(r[4] + r[5] for r in L) / len(L) / 2; nb = sum(r[6] + r[7] for r in L) / len(L) / 2
    se_t = 0.5 / math.sqrt(2 * nt); se_b = 0.5 / math.sqrt(2 * nb)
    sd = lambda v: math.sqrt(sum((x - sum(v) / len(v)) ** 2 for x in v) / (len(v) - 1)) if len(v) > 1 else 0
    print(f"{k}: pairs {len(L)}; per term mean {sum(t)/len(t):.5f} range [{min(t):.5f}, {max(t):.5f}] (binomial se {se_t:.5f}); "
          f"per block mean {sum(b)/len(b):.4f} sd {sd(b):.4f} range [{min(b):.4f}, {max(b):.4f}] (binomial se {se_b:.4f})")
