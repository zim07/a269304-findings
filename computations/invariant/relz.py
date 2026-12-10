import glob, math
tot = {}
for fn in glob.glob('r_*.txt'):
    for line in open(fn):
        if line.startswith('MEET'): print('MEET!', fn); continue
        h, rest = line.split('|'); m, n = map(int, h.split()); v = list(map(int, rest.split()))
        dm = v[0::3]; fa = v[1::3]; fb = v[2::3]
        obs, exp = tot.setdefault(m, ([0]*m, [0.0]*m))
        for r in range(m):
            obs[r] += dm[r]
            exp[r] += n * sum(fa[s] * fb[(s + r) % m] for s in range(m)) / (n * n)
for m in sorted(tot):
    obs, exp = tot[m]; chi = sum((o-e)**2/e for o, e in zip(obs, exp) if e > 0); df = m - 1
    k = 2/(9*df); z = ((chi/df)**(1/3) - (1-k))/math.sqrt(k)
    worst = min(range(m), key=lambda r: obs[r]/exp[r] if exp[r] else 9)
    print(f"d mod {m:2d}: n={sum(obs)}, z={z:5.2f}, min obs/exp = {obs[worst]/exp[worst]:.3f} at d≡{worst}")
