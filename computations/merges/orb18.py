# orb18.py : per-family mean number of deep siblings per orbit term (depth>=D, D=1..4) at [1e13,1.03e13] for the 18
# surviving families, model value (uniform sample logs/w_1e13.txt) and a homogeneity chi^2 across families.
import math
from orbval import loadO, loadW
starts = open('../trunks18/starts18.txt').read().split()
W = loadW('logs/w_1e13.txt')
model = []
for D in range(1, 5):
    num = den = 0
    for c, K, ws in W:
        k = sum(1 for w in ws if w[D-1] > 0); num += k*(k-1); den += k
    model.append(num/den)
rows = []
print('start            terms   ' + '   '.join(f'D={D}: mean +- 2se' for D in range(1, 5)))
for s in starts:
    O = loadO(f'logs/o18_{s}.txt'); out = []
    for D in range(1, 5):
        sib = [sum(1 for i, w in enumerate(ws) if i != j and w[D-1] > 0) for c, K, j, ws in O if j >= 0]
        m = sum(sib)/len(sib); se = (sum((x-m)**2 for x in sib)/(len(sib)-1))**0.5/len(sib)**0.5; out.append((m, se))
    rows.append((s, len(O), out))
    print(f'{s:>14s} {len(O):7d}   ' + '   '.join(f'{m:6.3f} +- {2*se:.3f}' for m, se in out))
print('model (uniform y, size-biased)   ' + '   '.join(f'{m:6.3f}         ' for m in model))
for D in range(4):
    ms = [r[2][D][0] for r in rows]; ses = [r[2][D][1] for r in rows]; w = [1/s**2 for s in ses]
    pooled = sum(a*b for a, b in zip(ms, w))/sum(w); chi2 = sum((m-pooled)**2/s**2 for m, s in zip(ms, ses))
    print(f'D={D+1}: pooled {pooled:.3f}, min {min(ms):.3f}, max {max(ms):.3f}, homogeneity chi2 = {chi2:.1f} on 17 dof (5% crit 27.6)')
