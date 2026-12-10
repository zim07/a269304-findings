# mtheory.py W-FILE [W-FILE...] : predicted merge excess M over the hazard model (uniform over images, class mod 60),
# from the local preimage structure. Input: "W y%60 Kall Kodd  W1,..,WD per odd preimage" lines (feat w).
# For weight w(x) of preimage x (visit density of an orbit at x, up to a constant):
#   true pair-collision rate  ~ sum_y [ (sum_x w)^2 - sum_x w^2 ]      (two distinct preimages of the same y)
#   hazard model rate         ~ sum_c S_c^2 / I_c,  S_c = sum_{y in c} sum_x w(x) (orbit terms in class c), I_c = images in c
#   classless model           ~ (sum_y sum_x w)^2 / I
# Weights: D=0: w=1 for every odd x (random odd starts); D>=1: w = W_D(x) (number of D-step ancestors, flow from
# uniform starts D steps back); 'dep>=D': w = 1 if W_D(x) > 0 (uniform on odd vertices with a backward chain of length D).
import sys, random
from collections import defaultdict
def load(fn):
    ys = []
    for line in open(fn):
        if not line.startswith('W '): continue
        t = line.split(); c = int(t[1]); Kall = int(t[2])
        ws = [tuple(map(int, s.split(','))) for s in t[4:]]
        ys.append((c, Kall, ws))
    return ys
def M(ys, wf):
    num = 0.0; S = defaultdict(float); I = defaultdict(int); tot = 0.0; nI = 0
    for c, Kall, ws in ys:
        if Kall > 0: I[c] += 1; nI += 1
        w = [wf(x) for x in ws]; s = sum(w)
        num += s*s - sum(v*v for v in w); S[c] += s; tot += s
    den_c = sum(S[c]**2 / I[c] for c in S if I[c] > 0)
    return num / den_c, num * nI / tot**2
def boot(ys, wf, B=20):
    # batch means: statistic on B disjoint batches; 95% CI of the full-sample value ~ full +- 2*sd/sqrt(B)
    n = len(ys) // B; vals = [M(ys[i*n:(i+1)*n], wf)[0] for i in range(B)]
    m = sum(vals)/B; sd = (sum((v-m)**2 for v in vals)/(B-1))**0.5; full = M(ys, wf)[0]
    return full - 2*sd/B**0.5, full + 2*sd/B**0.5
for fn in sys.argv[1:]:
    ys = load(fn)
    D = max((len(w[0]) for _, _, w in ys if w), default=0)
    print(f"{fn}: {len(ys)} odd y, images {sum(1 for y in ys if y[1]>0)}")
    rows = [('D=0 (w=1, random odd starts)', lambda x: 1.0)]
    for d in range(1, D+1): rows.append((f'D={d} flow w=W_{d}', (lambda d: lambda x: float(x[d-1]))(d)))
    for d in range(1, D+1): rows.append((f'uniform on depth>={d}', (lambda d: lambda x: 1.0 if x[d-1] > 0 else 0.0)(d)))
    for name, wf in rows:
        mc, ml = M(ys, wf); lo, hi = boot(ys, wf)
        print(f"  {name:34s} M_class60 = {mc:6.3f}  (95% boot {lo:.3f}-{hi:.3f})   M_classless = {ml:6.3f}")
