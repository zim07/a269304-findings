# mfit.py LOG... : MLE of the hazard multiplier M (observed merges / model exposure, pure-death process with rate
# M*lam(h)*k(k-1)/2; lam from scratch/hazard/hazard.py, exactly as scratch/hazard3/fit.py) for each mz log, over the
# established part of the run: from the first quarter-decade mark >= 3*(top of the start range) to the end of the run.
# Pooled line: sum of merges / sum of exposures over the given logs (logs share trunks, so this is descriptive).
import sys, math, os, io, contextlib
HD = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'hazard'); cwd = os.getcwd(); os.chdir(HD)
src = open('hazard.py').read().split('L = lambda')[0]; g = {}
with contextlib.redirect_stdout(io.StringIO()): exec(src, g)
lam = g['lam']; os.chdir(cwd)
def lamseg(a, b):
    s = 0.0; x = a
    while x < b - 1e-12:
        j = int(math.floor(4 * x + 1e-9)); e = min(b, (j + 1) / 4)
        s += lam.get(j, 0.0) * (e - x) * 4; x = e
    return s
N = A = 0
for fn in sys.argv[1:]:
    marks, merges, hi = {}, [], None
    for line in open(fn):
        t = line.split()
        if line.startswith('# mz'): hi = int(line.split('[')[1].split(']')[0].split(',')[1])
        elif t and t[0] == 'MARK': marks[int(t[1])] = int(t[3])
        elif t and t[0] == 'M': merges.append(math.log10(int(t[1])))
    j0 = math.ceil(4 * math.log10(3 * hi)); j1 = max(marks)
    if j0 not in marks or j1 <= j0: continue
    a, b = j0 / 4, j1 / 4; k = marks[j0]; x = a; n = 0; Ex = 0.0
    for m in sorted(m for m in merges if a < m <= b):
        Ex += k * (k - 1) / 2 * lamseg(x, m); k -= 1; n += 1; x = m
    Ex += k * (k - 1) / 2 * lamseg(x, b)
    N += n; A += Ex
    lo, up = (max(n - 2 * n**0.5, 0) / Ex, (n + 2 * n**0.5 + 2) / Ex) if Ex > 0 else (0, 0)
    print(f'{fn:22s} [1e{a:.2f},1e{b:.2f}] live {marks[j0]:3d} -> {k:3d}  merges {n:3d}  exposure {Ex:7.3f}  M = {n/Ex if Ex else 0:5.2f} (~95% {lo:.2f}-{up:.2f})')
print(f'POOLED: merges {N}, exposure {A:.3f}, M = {N/A:.2f}')
