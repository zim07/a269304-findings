# fit.py runfile : compare observed trunk merges with the hazard model (lam from scratch/hazard/hazard.py)
# and fit the multiplier M by maximum likelihood (pure-death process with rate M*lam(h)*k(k-1)/2).
import sys, math, os, io, contextlib
HD = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'hazard'); cwd = os.getcwd(); os.chdir(HD)
src = open('hazard.py').read().split('L = lambda')[0]; g = {}
with contextlib.redirect_stdout(io.StringIO()): exec(src, g)
lam = g['lam']; os.chdir(cwd)
marks, merges = {}, []
for line in open(sys.argv[1]):
    if line.startswith('MARK'):
        t = dict(kv.split('=') for kv in line.split()[1:]); marks[int(t['j'])] = int(t['live'])
    elif line.startswith('MERGE'):
        t = dict(kv.split('=') for kv in line.split()[1:]); merges.append(float(t['log10']))
jmax = max(marks)
def lamseg(a, b):  # integral of lambda over log10-height interval [a,b] (lam uniform in log within a bin)
    s = 0.0; x = a
    while x < b - 1e-12:
        j = int(math.floor(4 * x + 1e-9)); e = min(b, (j + 1) / 4)
        s += lam.get(j, 0.0) * (e - x) * 4; x = e
    return s
def pred(k0, a, b, M):
    u = math.log(k0 / (k0 - 1)) + M * lamseg(a, b) / 2; return 1 / (1 - math.exp(-u))
def mle(a, b):
    k = None; ms = sorted(m for m in merges if a < m <= b)
    # live count at a: count at mark if a is a mark
    k = marks[int(round(4 * a))]; A = 0.0; x = a; n = 0
    for m in ms:
        A += k * (k - 1) / 2 * lamseg(x, m); k -= 1; n += 1; x = m
    A += k * (k - 1) / 2 * lamseg(x, b)
    return n, A
def chi2q(df, p):  # Wilson-Hilferty approximation
    z = {0.025: -1.959964, 0.975: 1.959964, 0.16: -0.994458, 0.84: 0.994458}[p]
    return df * (1 - 2 / (9 * df) + z * math.sqrt(2 / (9 * df))) ** 3
print(f"file {sys.argv[1]}: live trunks at quarter-decade marks:")
print("  " + "  ".join(f"1e{j/4:g}:{marks[j]}" for j in sorted(marks) if j % 2 == 0))
print("merge heights above 1e13 (log10):", " ".join(f"{m:.2f}" for m in merges if m > 13))
for (a, b) in [(13, 15), (13, jmax / 4), (15, jmax / 4), (12.5, 13), (12.25, 13), (14, jmax / 4)]:
    if int(round(4 * a)) not in marks or b <= a: continue
    k0 = marks[int(round(4 * a))]; kb = marks[int(round(4 * b))]
    n, A = mle(a, b)
    s = f"[1e{a:g},1e{b:g}]: live {k0} -> {kb} (observed merges {k0-kb}); model merges"
    s += "".join(f"  M={M}: {k0 - pred(k0, a, b, M):.2f}" for M in (1, 3, 10))
    print(s)
    if n > 0:
        lo, hi = chi2q(2 * n, 0.025) / (2 * A), chi2q(2 * n + 2, 0.975) / (2 * A)
        l1, h1 = chi2q(2 * n, 0.16) / (2 * A), chi2q(2 * n + 2, 0.84) / (2 * A)
        print(f"      MLE M = {n/A:.2f}  (68%: {l1:.2f}-{h1:.2f}, 95%: {lo:.2f}-{hi:.2f}; n={n}, exposure {A:.3f})")
    else:
        print(f"      no merges; 95% upper bound M < {3.689/A:.2f} (exposure {A:.3f})")
