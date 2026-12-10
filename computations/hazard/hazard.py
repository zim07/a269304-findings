# hazard.py: expected collisions per quarter-decade between two independent trunks, from
# orbit class counts (bins1/binsB, class mod 60) and sampled image densities per decade (imgdens.txt).
import math
img = {}
for line in open('imgdens.txt'):
    a, b = line.split('|'); t = a.split(); k = int(t[1]); S = int(t[3])
    cls = [tuple(map(int, v.split('/'))) for v in b.split()]
    img[k] = {2*i+1: cls[i][0] / S for i in range(30)}   # P(odd y in decade is an image and in class c)
def bins(fn):
    d = {}
    for line in open(fn):
        a, b = line.split('|'); j = int(a.split()[1]); d[j] = list(map(int, b.split()))
    return d
b1, bB = bins('bins1.txt'), bins('binsB.txt')
lam = {}
for j in sorted(set(b1) & set(bB)):
    if j < 36: continue                      # skip the partial first bin of 336798560
    k = j // 4; lo = 10 ** (j / 4); hi = 10 ** ((j + 1) / 4); odd = (hi - lo) / 2
    if k not in img: continue
    s = 0.0
    for i in range(30):
        c = 2*i+1; Ic = img[k][c] * odd
        if Ic > 0: s += b1[j][i] * bB[j][i] / Ic
    lam[j] = s
    # uniform-class version (no residue structure) for comparison
for j in sorted(lam):
    if j % 4 == 0:
        dec = sum(lam.get(j+t, 0) for t in range(4))
        n1 = sum(sum(b1[j+t]) for t in range(4) if j+t in b1)
        print(f"decade 10^{j//4}: terms/decade (orbit 1) {n1:>9}, expected collisions per pair {dec:.3g}")
L = lambda h: lam[int(math.floor(4*math.log10(h)))]
def run(k0, h0, h1):
    # integrate dk = -lam * k(k-1)/2 over quarter bins from h0 to h1
    # exact solution of dk/dt = -lam k(k-1)/2:  ln(k/(k-1)) grows by Lambda/2
    j0 = int(round(4*math.log10(h0))); j1 = int(round(4*math.log10(h1)))
    Lam = sum(MULT * lam[j] for j in range(j0, j1) if j in lam)
    u = math.log(k0/(k0-1)) + Lam/2
    return 1/(1-math.exp(-u))
MULT = 1.0
def calib(k0, h0, h1, kobs):
    global MULT
    lo, hi = 0.01, 1000.0
    for _ in range(80):
        MULT = math.sqrt(lo*hi)
        if run(k0, h0, h1) > kobs: lo = MULT
        else: hi = MULT
    m = MULT; MULT = 1.0; return m
print("\nValidation (trunks alive, model vs observed):")
print(f"  B=1e11: 14 trunks at 1e12 -> model {run(14,1e12,10**13.25):.1f} at 2.37e13 (observed 7)")
print(f"  B=1e11:  7 trunks at 2.37e13 -> model {run(7,10**13.25,1e18):.2f} at 1e18 (observed 7)")
print(f"  B=1e11: 80 trunks at 1.33e11 -> model {run(80,10**11.0+0,1e12):.1f} at 1e12 (observed 14)")
print(f"  B=1e10:  4 trunks at 1e11 -> model {run(4,1e11,1e12):.2f} at 1e12 (observed 2)")
print(f"  B=1e9:   3 trunks at 4.2e9 -> model {run(3,10**9.5,1e11):.2f} at 1e11 (observed 3)")
print("\nCalibration multiplier needed to reproduce observed merges:")
print(f"  B=1e11, 14 -> 7 over 1e12..2.37e13: x{calib(14,1e12,10**13.25,7):.2f}")
print(f"  B=1e11, 80 -> 14 over 1.33e11..1e12: x{calib(80,10**11.125,1e12,14):.2f}")
print(f"  B=1e10,  4 -> 2 over 1e11..1e12:     x{calib(4,1e11,1e12,2):.2f}")
# power-law fit of lambda per decade over 10^12..10^18 and the tail beyond 10^18
xs, ys = [], []
for j in range(44, 68, 4):
    dec = sum(lam[j+t] for t in range(4)); xs.append(j/4); ys.append(math.log10(dec))
n = len(xs); mx = sum(xs)/n; my = sum(ys)/n
slope = sum((x-mx)*(y-my) for x,y in zip(xs,ys)) / sum((x-mx)**2 for x in xs); icpt = my - slope*mx
print(f"\nFit: log10(collisions per decade) = {icpt:.2f} + {slope:.3f}*log10(h)  (h = 10^11..10^17)")
tail = sum(10**(icpt + slope*d) for d in range(18, 400))
print(f"Expected collisions after 10^18 for one pair: {tail:.2e}  => P(meet) ~ {1-math.exp(-tail):.2e}")
tail13 = sum(10**(icpt + slope*d) for d in range(13, 400))
print(f"(for comparison, after 10^13: {tail13:.3f})")
for M in (3, 10, 30):
    print(f"  with multiplier x{M}: expected collisions after 10^18 = {M*tail:.2e}")
