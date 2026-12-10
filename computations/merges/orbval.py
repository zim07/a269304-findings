# orbval.py O-FILE W-FILE : check the 'walker on deep vertices' model on real orbit terms.
# O-FILE: feat o output (orbit terms y: "O y%60 Kall Kodd j W-lists", j = index of the true predecessor among odd preimages)
# W-FILE: feat w output (uniform odd y at the same height).
# Reports, for depth threshold D = 1..4:
#   (a) mean number of OTHER odd preimages of y with depth >= D (= siblings of the orbit's own predecessor that another
#       established orbit could occupy): orbit terms vs model prediction sum K_D(K_D-1) / sum K_D (size-biased uniform y);
#   (b) class (y mod 60) distribution of orbit terms vs model S_c (total variation distance);
#   (c) M recomputed with the REAL orbit class distribution in the hazard-model denominator (as in scratch/hazard3's fit).
import sys
from collections import defaultdict
def loadW(fn):
    out = []
    for line in open(fn):
        if not line.startswith('W '): continue
        t = line.split(); out.append((int(t[1]), int(t[2]), [tuple(map(int, s.split(','))) for s in t[4:]]))
    return out
def loadO(fn):
    out = []
    for line in open(fn):
        if not line.startswith('O '): continue
        t = line.split(); out.append((int(t[1]), int(t[2]), int(t[4]), [tuple(map(int, s.split(','))) for s in t[5:]]))
    return out
if __name__ == '__main__':
    O = loadO(sys.argv[1]); W = loadW(sys.argv[2])
    print(f'{sys.argv[1]}: {len(O)} orbit terms; {sys.argv[2]}: {len(W)} uniform odd y')
    nopred = sum(1 for o in O if o[2] < 0); print(f'  terms whose predecessor is not among the odd preimages: {nopred}')
    for D in range(1, 5):
        # (a)
        sib = [sum(1 for i, w in enumerate(ws) if i != j and w[D-1] > 0) for c, K, j, ws in O if j >= 0]
        obs = sum(sib) / len(sib)
        num = den = 0
        S = defaultdict(float); I = defaultdict(int)
        for c, K, ws in W:
            k = sum(1 for w in ws if w[D-1] > 0); num += k*(k-1); den += k; S[c] += k
            if K > 0: I[c] += 1
        pred = num / den
        # (b)
        nO = defaultdict(int)
        for c, K, j, ws in O: nO[c] += 1
        tot = sum(S.values()); tv = 0.5 * sum(abs(nO[c]/len(O) - S[c]/tot) for c in set(S) | set(nO))
        # (c) M with real orbit class fractions f_c: M = sum K(K-1) / (sum K)^2 / sum_c f_c^2/I_c
        den_real = sum((nO[c]/len(O))**2 / I[c] for c in nO if I[c] > 0)
        den_model = sum((S[c]/tot)**2 / I[c] for c in S if I[c] > 0)
        M_real = num / den**2 / den_real; M_model = num / den**2 / den_model
        se = (sum((s-obs)**2 for s in sib)/(len(sib)-1))**0.5 / len(sib)**0.5
        print(f'  D={D}: other siblings with depth>=D per orbit term: observed {obs:.3f} (+-{2*se:.3f})  model {pred:.3f}'
              f' | class TV distance orbit vs model {tv:.3f} | M with real orbit classes {M_real:.2f} (model classes {M_model:.2f})')
