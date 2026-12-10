# q14.py : (1) per-event table of distinct established merges (R = v/max(s1,s2) >= 3) -> merges_established.tsv
#          (2) descriptive comparison real vs baselines (means / medians of key quantities)
#          (3) Q4: the other agents' merge facts on our data (which are automatic)
import os, subprocess, math, statistics as st
os.chdir(os.path.dirname(os.path.abspath(__file__)))
from analyze import load_merges, load_baseline, baseline_rows
import random
ev = load_merges(); bl = load_baseline()
est = sorted((e[1] for e in ev.values() if e[1]['y'] >= 3 * max(e[1]['s1'], e[1]['s2'])), key=lambda r: r['y'])
fac = subprocess.run(['./feat', 'f'], input=''.join(f"{r['y']-1}\n" for r in est), capture_output=True, text=True).stdout.splitlines()
fac = {int(l.split(' =')[0]) + 1: l.split('= ')[1] for l in fac}
cols = 'y x1 x2 p1 p2 c1 c2 s1 s2 n1 n2 k1 k2 b1 b2 live Kall K1 K3 tau Om d1 d2 w1x1 w1x2 w3x1 w3x2 g'.split()
with open('merges_established.tsv', 'w') as f:
    f.write('# distinct sibling merges with v >= 3*max(least starts); R = v/max(s1,s2); y-1 factorisation last\n')
    f.write('\t'.join(cols + ['R', 'run', 'y-1']) + '\n')
    for r in est:
        f.write('\t'.join(str(r[c]) for c in cols) + f"\t{r['y']/max(r['s1'],r['s2']):.1f}\t{r['run']}\t{fac.get(r['y'],'?')}\n")
print(f'established (R>=3) distinct merges: {len(est)}; R>=10: {sum(1 for r in est if r["y"] >= 10*max(r["s1"], r["s2"]))}'
      f'; R>=100: {sum(1 for r in est if r["y"] >= 100*max(r["s1"], r["s2"]))}')
print(f'height range log10 y: {math.log10(est[0]["y"]):.2f} .. {math.log10(est[-1]["y"]):.2f}')
def qt(v):
    v = sorted(v); n = len(v); return f'min {v[0]:.3g}  q25 {v[n//4]:.3g}  median {v[n//2]:.3g}  q75 {v[3*n//4]:.3g}  max {v[-1]:.3g}'
print('Q1 descriptive (established, R>=3):')
for name, f in [('R = y/max(s1,s2)', lambda r: r['y']/max(r['s1'], r['s2'])), ('log10 y', lambda r: math.log10(r['y'])),
                ('clock k (both sides)', None), ('family size n (both sides)', None), ('y / b (height since last merge of the family)', None),
                ('log c1/log y', lambda r: r['lc1']), ('log c2/log y', lambda r: r['lc2']), ('Kall(y)', lambda r: r['Kall']), ('K1(y)', lambda r: r['K1']),
                ('tau(y-1)', lambda r: r['tau'])]:
    if name.startswith('clock'): vals = [r['k1'] for r in est] + [r['k2'] for r in est]
    elif name.startswith('family size'): vals = [r['n1'] for r in est] + [r['n2'] for r in est]
    elif name.startswith('y / b'): vals = [r['y']/r['b1'] for r in est] + [r['y']/r['b2'] for r in est]
    else: vals = [f(r) for r in est]
    print(f'  {name:46s} {qt(vals)}')
# ---- (2) descriptive: real vs baselines
rng = random.Random(3)
qs = {'K1(y)': lambda r: r['K1'], 'K3(y)': lambda r: r['K3'], 'Kall(y)': lambda r: r['Kall'], 'tau(y-1)': lambda r: r['tau'],
      'Omega(y-1)': lambda r: r['Om'], 'log c1/log y': lambda r: r['lc1'], 'log c2/log y': lambda r: r['lc2'],
      '#pre(x1)': lambda r: r['np1'], '#pre(x2)': lambda r: r['np2'], 'W3(x1)': lambda r: r['w3x1'], 'W3(x2)': lambda r: r['w3x2'],
      'c1=1 (x1 prime)': lambda r: float(r['c1'] == 1), 'c2 prime': lambda r: float(r['c2pr'] == 1), 'godd>1': lambda r: float(r['godd'] > 1)}
real = [r for r in est if r['y'] in bl and bl[r['y']]['P']]
print(f'\nmeans (real n={len(real)}) vs matched baselines (weighted means over each merge window, averaged):')
print(f"  {'quantity':18s} {'real':>9s} " + ' '.join(f'{k:>9s}' for k in ('U', 'W', 'W3', 'F1', 'F3')))
for name, f in qs.items():
    out = [st.mean(f(r) for r in real)]
    for kind in ('U', 'W', 'W3', 'F1', 'F3'):
        vals = []
        for r in real:
            rows = baseline_rows(bl, r['y'], kind, rng)
            if rows: W = sum(w for _, w in rows); vals.append(sum(w * f(b) for b, w in rows) / W)
        out.append(st.mean(vals))
    print(f'  {name:18s} ' + ' '.join(f'{v:9.3f}' for v in out))
# ---- (3) Q4
n = len(est)
odd = sum(1 for r in est if r['x1'] % 2 and r['x2'] % 2)
nonleaf = sum(1 for r in est if r['d1'] >= 1 and r['d2'] >= 1)
v2eq = sum(1 for r in est if r['v2p1'] == r['v2p2'])
v2y = sum(1 for r in est if r['v2p1'] == r['v2'])
pgt = sum(1 for r in est if r['p1'] > r['p2'])
g120 = sum(1 for r in est if r['g'] <= 120)
print(f'\nQ4 on {n} established merges: both preimages odd {odd}; both non-leaves {nonleaf}; v2(p1+1)=v2(p2+1) {v2eq}; '
      f'= v2(y-1) {v2y}; P(x1)>P(x2) {pgt}; gcd(p1+1,p2+1)<=120 {g120} ({g120/n:.3f})')
allP = [b for r in real for b, _ in baseline_rows(bl, r['y'], 'W3', rng)]
print(f'  baseline W3 pairs: gcd<=120 fraction {sum(1 for b in allP if b["g"] <= 120)/len(allP):.3f} (n={len(allP)})')
# product transport identity T(dx) = d T(x) - (d-1) iff P(d) <= P(x), odd d >= 3 (brute force, small numbers)
def gpf(n):
    p, best = 2, 1
    while p * p <= n:
        while n % p == 0: best = p; n //= p
        p += 1
    return max(best, n) if n > 1 else best
T = lambda x: x + x // gpf(x) + 1
bad = 0; tot = 0
for x in range(2, 3000):
    for d in range(3, 60, 2):
        tot += 1; lhs = T(d * x) == d * T(x) - (d - 1)
        if lhs != (gpf(d) <= gpf(x)): bad += 1
print(f'  product transport identity: {tot} cases (2<=x<3000, odd 3<=d<60), exceptions {bad}')
# ---- near-always scan (Q3): feature values (cumulative thresholds included) holding at >= 90% of real merges, with baseline rates
from analyze import FEAT
print('\nnear-always scan: feature values true for >= 90% of real established merges, and their rate in baselines U / W / F3')
tests = dict()
for name, f in FEAT.items():
    vals = set(str(f(r)) for r in real)
    for v in vals: tests[f'{name} = {v}'] = (lambda f, v: lambda r: str(f(r)) == v)(f, v)
for k, f in [('K1(y)>=3', lambda r: r['K1'] >= 3), ('K3(y)>=3', lambda r: r['K3'] >= 3), ('Kall(y)>=8', lambda r: r['Kall'] >= 8),
             ('tau(y-1)>=48', lambda r: r['tau'] >= 48), ('W3(x1)>=1 and W3(x2)>=1', lambda r: r['w3x1'] > 0 and r['w3x2'] > 0),
             ('#pre(x1)>=2 and #pre(x2)>=2', lambda r: r['np1'] >= 2 and r['np2'] >= 2), ('3|y-1 or 5|y-1', lambda r: r['v3'] > 0 or r['v5'] > 0)]:
    tests[k] = f
for k, f in tests.items():
    fr = sum(1 for r in real if f(r)) / len(real)
    if fr < 0.9: continue
    base = []
    for kind in ('U', 'W', 'F3'):
        vals = []
        for r in real:
            rows = baseline_rows(bl, r['y'], kind, rng)
            if rows: W = sum(w for _, w in rows); vals.append(sum(w for b, w in rows if f(b)) / W)
        base.append(st.mean(vals))
    print(f'  {k:45s} real {fr:.3f}   U {base[0]:.3f}   W {base[1]:.3f}   F3 {base[2]:.3f}')
