# gen.py hintfile prefix S X [maxseg] : emit Lean segment theorems for one orbit.
# Segment k covers orbit terms x_i..x_j (j-i+1 = S steps, last segment ends at X); threshold T_k = x_j
# (= X for the last), statement: runH T_k fuel x_i H_k = x_{j+1}.
import sys
W = 1 << 48
def load(fn):
    terms, hints = [], []
    for line in open(fn):
        t = line.split()
        if t[0] == 'EXIT':
            ex = int(t[1]); break
        terms.append(int(t[0])); hints.append([int(v) for v in t[1:]])
    return terms, hints, ex
def segments(fn, S, X):
    terms, hints, ex = load(fn)
    out = []
    i = 0; n = len(terms)
    while i < n:
        j = min(i + S, n) - 1
        T = terms[j] if j < n - 1 else X
        nxt = terms[j + 1] if j < n - 1 else ex
        digs = [h for k in range(i, j + 1) for h in hints[k]]
        H = 0
        for d in reversed(digs):
            assert 0 < d < W
            H = H * W + d
        out.append((T, j - i + 2, terms[i], H, nxt))
        i = j + 1
    return out, terms[0], ex
if __name__ == '__main__':
    fn, prefix, S, X = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(float(sys.argv[4]))
    maxseg = int(sys.argv[5]) if len(sys.argv) > 5 else None
    segs, start, ex = segments(fn, S, X)
    if maxseg: segs = segs[:maxseg]
    for k, (T, fuel, x0, H, nxt) in enumerate(segs):
        print(f"theorem {prefix}_{k} : runH {T} {fuel} {x0} {hex(H)} = {nxt} := by decide +kernel\n")
