import glob, math, collections
T = {}
for fn in sorted(glob.glob('f_*.txt')):
    a = fn[2:-4]; d = collections.defaultdict(dict)
    for line in open(fn):
        name, b, c = line.rsplit(' ', 2); d[name][int(b)] = int(c)
    T[a] = d
feats = list(next(iter(T.values())).keys())
res = []
for f in feats:
    for a in T:
        o = T[a][f]; other = collections.Counter()
        for b2 in T:
            if b2 != a: other.update(T[b2][f])
        n = sum(o.values()); m = sum(other.values())
        chi = 0.0; df = -1; lo_o = lo_e = 0.0
        for b in set(o) | set(other):
            e = n * other.get(b, 0) / m
            if e < 10: lo_o += o.get(b, 0); lo_e += e; continue
            chi += (o.get(b, 0) - e) ** 2 / e; df += 1
        if lo_e >= 10: chi += (lo_o - lo_e) ** 2 / lo_e; df += 1
        k = 2 / (9 * df); z = ((chi / df) ** (1/3) - (1 - k)) / math.sqrt(k)
        res.append((z, f, a, df, n))
print(f"trunks: {len(T)}, features: {len(feats)}, tests: {len(res)}, terms per trunk ~{res[0][4]}")
for f in feats:
    zs = [r for r in res if r[1] == f]; zm = max(zs)
    print(f"{f:14s} df={zm[3]:3d}  max z = {zm[0]:5.2f} (trunk {zm[2]})")
print("largest 5 overall:", [(round(r[0], 2), r[1], r[2]) for r in sorted(res, reverse=True)[:5]])
