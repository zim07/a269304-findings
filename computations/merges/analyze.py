# analyze.py : features of real merges between established families vs matched baselines.
# Inputs: logs/fm_<run>.txt (feat m output per run), logs/bl_<run>.txt (feat s baseline output, matched per merge:
# lines "B v" followed by the feat s output for that merge's window). Writes a report to stdout.
# Data sets: A = seed-1 runs, B = seed-2 runs; a vertex v found in both is kept once (in A) -> 'shared' count reported.
import sys, glob, math, random, os
from collections import defaultdict
os.chdir(os.path.dirname(os.path.abspath(__file__)))
YC = 'y log10y y60 v2 v3 v5 v7 tau Om omega z0 z1 lP Kall Kodd K1 K2 K3'.split()
PC = ('x1 x2 p1 p2 c1 c2 lp1 lp2 lc1 lc2 c1pr c2pr Omc1 Omc2 v2p1 v2p2 v3p1 v3p2 v5p1 v5p2 g godd lPc1 lPc2 '
      'lPq1 lPq2 d1 d2 np1 np2 x1m12 x2m12').split()
MC = 's1 s2 n1 n2 k1 k2 b1 b2 live'.split()
WC = 'w1x1 w2x1 w3x1 w1x2 w2x2 w3x2'.split()   # W_1..W_3 (number of 1-,2-,3-step ancestors) of x1 and x2
def parse(t, extra):
    names = YC + PC + (MC if extra else []) + WC
    r = {}
    for k, v in zip(names, t[1:]):
        r[k] = float(v) if ('.' in v) else int(v)
    return r
def load_merges():
    ev = {}   # v -> (set, row)
    for fn in sorted(glob.glob('logs/fm_*.txt')):
        run = fn[8:-4]
        for line in open(fn):
            if not line.startswith('P '): continue
            r = parse(line.split(), True); r['run'] = run
            v = r['y']; ds = 'A' if ((v * 11400714819323198485) % 2**64) >> 63 == 0 else 'B'   # hash split of distinct vertices
            if v in ev:   # same vertex seen in several runs: keep the most established view (smallest max least start)
                if max(r['s1'], r['s2']) < max(ev[v][1]['s1'], ev[v][1]['s2']): ev[v][1] = r
                continue
            ev[v] = [ds, r, {ds}]
    return ev
def load_baseline():
    bl = defaultdict(lambda: {'Y': [], 'P': []})
    for fn in sorted(glob.glob('logs/bl_*.txt')):
        cur = None
        for line in open(fn):
            if line.startswith('B '): cur = int(line.split()[1]); continue
            if line.startswith('Y '): bl[cur]['Y'].append(parse(line.split(), False))
            elif line.startswith('P '): bl[cur]['P'].append(parse(line.split(), False))
    return bl
# ---- features: name -> function(row) -> category label
def cat(x, cuts):
    for c in cuts:
        if x <= c: return f'<={c}'
    return f'>{cuts[-1]}'
FEAT = {
 'W3(x1) 3-step ancestors': lambda r: cat(r['w3x1'], [0, 2, 8, 32, 128]), 'W3(x2) 3-step ancestors': lambda r: cat(r['w3x2'], [0, 2, 8, 32, 128]),
 'v2(y-1)': lambda r: cat(r['v2'], [1, 2, 3, 4]),
 '3|y-1': lambda r: r['v3'] > 0, '9|y-1': lambda r: r['v3'] > 1, '5|y-1': lambda r: r['v5'] > 0, '7|y-1': lambda r: r['v7'] > 0,
 'tau(y-1)': lambda r: cat(r['tau'], [16, 32, 64, 128, 256]),
 'Omega(y-1)': lambda r: cat(r['Om'], [4, 6, 8, 10]),
 'logP(y-1)/log y': lambda r: cat(r['lP'], [0.2, 0.4, 0.6, 0.8]),
 'Kall(y)': lambda r: cat(r['Kall'], [2, 4, 8, 16, 32]),
 'K1(y) odd non-leaf preimages': lambda r: cat(r['K1'], [2, 3, 4, 6, 10]),
 'K3(y) depth>=3 preimages': lambda r: cat(r['K3'], [1, 2, 3, 5, 8]),
 'y mod 12': lambda r: r['y'] % 12,
 'x1 prime (c1=1)': lambda r: r['c1'] == 1,
 'c1 prime': lambda r: r['c1pr'] == 1, 'c2 prime': lambda r: r['c2pr'] == 1,
 'Omega(c1)': lambda r: cat(r['Omc1'], [0, 1, 2, 3, 5]), 'Omega(c2)': lambda r: cat(r['Omc2'], [1, 2, 3, 5]),
 'log c1/log y': lambda r: cat(r['lc1'], [0.1, 0.3, 0.5, 0.7]), 'log c2/log y': lambda r: cat(r['lc2'], [0.3, 0.5, 0.7, 0.9]),
 'log p2/log y': lambda r: cat(r['lp2'], [0.1, 0.3, 0.5, 0.7]),
 '3|p1+1': lambda r: r['v3p1'] > 0, '3|p2+1': lambda r: r['v3p2'] > 0, '5|p1+1': lambda r: r['v5p1'] > 0, '5|p2+1': lambda r: r['v5p2'] > 0,
 'odd part of gcd(p1+1,p2+1)': lambda r: cat(r['godd'], [1, 3, 9, 30]),
 'gcd(p1+1,p2+1)<=120': lambda r: r['g'] <= 120,
 'logP(c2)/log p2': lambda r: cat(r['lPc2'], [0.3, 0.6, 0.9]),
 'logPodd(p2+1)/log(p2+1)': lambda r: cat(r['lPq2'], [0.3, 0.5, 0.7, 0.9]),
 'depth(x1),depth(x2) (cap 3)': lambda r: (r['d1'], r['d2']),
 '#preimages of x1': lambda r: cat(r['np1'], [1, 2, 4, 8, 16]), '#preimages of x2': lambda r: cat(r['np2'], [1, 2, 4, 8, 16]),
 'x1 mod 12': lambda r: r['x1m12'], 'x2 mod 12': lambda r: r['x2m12'],
}
def baseline_rows(bl, v, kind, rng):
    """kind U: uniform y with >=2 odd non-leaf preimages, one random pair; W: every pair (weight K1(K1-1)/2);
       W3: every pair with both preimages of depth >= 3 (cap)."""
    P = bl[v]['P']
    if kind == 'W': return [(r, 1.0) for r in P]
    if kind == 'W3': return [(r, 1.0) for r in P if r['d1'] >= 3 and r['d2'] >= 3]
    if kind == 'F1': return [(r, float(r['w1x1'] * r['w1x2'])) for r in P if r['w1x1'] * r['w1x2'] > 0]
    if kind == 'F3': return [(r, float(r['w3x1'] * r['w3x2'])) for r in P if r['w3x1'] * r['w3x2'] > 0]
    by = defaultdict(list)
    for r in P: by[r['y']].append(r)
    return [(rng.choice(rs), 1.0) for rs in by.values()]
def compare(real, bl, kind, label, out, minz=3.0):
    rng = random.Random(7)
    # matched baseline: each real merge contributes its own window's baseline, normalised to total weight 1
    res = {}
    for fname, f in FEAT.items():
        base = defaultdict(float); cnt = defaultdict(int); n = 0
        for r in real:
            rows = baseline_rows(bl, r['y'], kind, rng)
            if not rows: continue
            n += 1; cnt[f(r)] += 1; W = sum(w for _, w in rows)
            for b, w in rows: base[f(b)] += w / W
        for k in set(base) | set(cnt):
            fb = base[k] / n if n else 0; kk = cnt[k]
            e = n * fb; z = (kk - e) / math.sqrt(e * (1 - fb)) if 0 < fb < 1 else (float('inf') if kk > e else 0.0)
            res[(fname, str(k))] = (kk, n, fb, kk / e if e > 0 else float('inf'), z)
    return res
if __name__ == '__main__':
    ev = load_merges(); bl = load_baseline()
    print(f'# distinct sibling-merge vertices: {len(ev)}; in both data sets: {sum(1 for e in ev.values() if len(e[2]) > 1)}')
    defs = {
      'D1 (R>=3)': lambda r: r['y'] >= 3 * max(r['s1'], r['s2']),
      'D2 (R>=10)': lambda r: r['y'] >= 10 * max(r['s1'], r['s2']),
      'OLD(0.9)': lambda r: max(r['s1'], r['s2']) <= r['y'] ** 0.9,
    }
    allres = {}
    for dn, df in defs.items():
        for ds in 'AB':
            real = [e[1] for e in ev.values() if e[0] == ds and df(e[1]) and e[1]['y'] in bl and bl[e[1]['y']]['P']]
            print(f'\n## {dn}, data set {ds}: n = {len(real)} merges with a baseline')
            for kind in ('U', 'W', 'W3', 'F1', 'F3'):
                res = compare(real, bl, kind, dn, None); allres[(dn, ds, kind)] = res
                hits = sorted(((abs(z), key, v) for key, v in res.items() for z in [v[4]] if abs(z) >= 3), reverse=True)
                print(f'  baseline {kind}: {len(hits)} feature values with |z|>=3' + ('' if not hits else ':'))
                for az, key, (kk, n, fb, ratio, z) in hits[:12]:
                    print(f'    {key[0]:32s} = {key[1]:10s} real {kk:4d}/{n} ({kk/n:.3f})  base {fb:.3f}  ratio {ratio:5.2f}  z {z:+6.1f}')

    # ---- replication summary (stop-rule bar: ratio >= 2 or <= 0.5, |z| >= 5, same sign, in both A and B)
    print('\n## Replication summary: feature values with |z|>=5 and ratio>=2 (or <=0.5) in BOTH data sets')
    for dn in defs:
        for kind in ('U', 'W', 'W3', 'F1', 'F3'):
            a, b = allres.get((dn, 'A', kind), {}), allres.get((dn, 'B', kind), {})
            hit = []
            for key in set(a) & set(b):
                (ka, na, fa, ra, za), (kb, nb, fb, rb, zb) = a[key], b[key]
                strong = lambda r, z: abs(z) >= 5 and (r >= 2 or r <= 0.5)
                if strong(ra, za) and strong(rb, zb) and za * zb > 0: hit.append((key, ra, za, rb, zb))
            n3 = (sum(1 for v in a.values() if abs(v[4]) >= 3), sum(1 for v in b.values() if abs(v[4]) >= 3), len(a))
            print(f'  {dn:12s} baseline {kind:3s}: |z|>=3 values A {n3[0]:3d}, B {n3[1]:3d} (of ~{n3[2]} tested); replicated strong: {len(hit)}'
                  + ''.join(f'\n      {k[0]} = {k[1]}: A ratio {ra:.2f} z {za:+.1f} | B ratio {rb:.2f} z {zb:+.1f}' for k, ra, za, rb, zb in sorted(hit)))
