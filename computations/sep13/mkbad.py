# mkbad.py : sanity check for the 1e13 segments. Writes TestBad.lean with the top segment of the orbit of 1
# (o1_176, ends at X = 1e13) in three versions: correct (must pass), wrong next value (+2, must fail), and the
# first Lucas certificate of the segment with one exponent e increased by 1 (must fail).
import os
HERE = os.path.dirname(os.path.abspath(__file__))
exec(open(os.path.join(HERE, '..', 'sep', 'gen.py')).read().split("if __name__")[0])
BIG = 17180131329
X = 10**13; S = 1000
terms, hints, ex = load(os.path.join(HERE, 'L1_1e13.txt'))
k = 176; i = k * S; n = len(terms); j = min(i + S, n) - 1
assert j == n - 1
T = X; nxt = ex; fuel = j - i + 2
def pcert(t, p, q):
    """skip the certificate of q starting at t[p]; return (new index, index of first exponent or None)"""
    if q < BIG: return p, None
    m = t[p + 1]; p += 2; first = None
    for _ in range(m):
        r, e = t[p], t[p + 1]
        if first is None: first = p + 1
        p = pcert(t, p + 2, r)[0]
    return p, first
def find_exp(t):
    p, f = pcert(t, 1, t[0])
    if f is not None: return f
    while p < len(t):
        p, f = pcert(t, p + 1, t[p])
        if f is not None: return f
    return None
hs = [list(h) for h in hints[i:j + 1]]
for li, h in enumerate(hs):
    f = find_exp(h)
    if f is not None: break
print('corrupting line', li, 'term', terms[i + li], 'hint', h[:12], 'exponent index', f, 'value', h[f])
def pack(hl):
    digs = [d for h in hl for d in h]; H = 0
    for d in reversed(digs): H = H * W + d
    return H
H = pack(hs)
hs2 = [list(h) for h in hs]; hs2[li][f] += 1
H2 = pack(hs2)
L = ["import A269304.SeparationL", "set_option Elab.async false", "namespace OMA.A269304.T13bad",
     "open OMA.S_oeis_a269304 OMA.A269304",
     f"theorem good : runL {T} {fuel} {terms[i]} {hex(H)} = {nxt} := by decide +kernel",
     f"theorem bad_next : runL {T} {fuel} {terms[i]} {hex(H)} = {nxt + 2} := by decide +kernel",
     f"theorem bad_cert : runL {T} {fuel} {terms[i]} {hex(H2)} = {nxt} := by decide +kernel",
     "end OMA.A269304.T13bad"]
open(os.path.join(HERE, 'TestBad.lean'), 'w').write("\n".join(L) + "\n")
