# brute_check.py: brute-force check of feat's preimage counts (Kall, Kodd, K1, K2, K3) for y <= 2e5.
import subprocess, sys
N = 200000
gpf = list(range(N+1)); 
for p in range(2, N+1):
    if gpf[p] == p:
        for m in range(2*p, N+1, p): gpf[m] = p
gpf[1] = 1
pre = [[] for _ in range(N+2)]
for x in range(1, N+1):
    t = x + x // gpf[x] + 1
    if t <= N: pre[t].append(x)
dep = {}
def depth(x, cap=3):
    if cap == 0 or not pre[x]: return 0
    return min(cap, 1 + max(depth(z, cap-1) for z in pre[x]))
out = subprocess.run(['./feat', 's', '100000', '199999', '3000', '9'], capture_output=True, text=True).stdout
bad = 0; n = 0
for line in out.splitlines():
    if not line.startswith('Y '): continue
    t = line.split(); y = int(t[1]); Kall, Kodd, K1, K2, K3 = map(int, t[14:19])
    xs = pre[y]; od = [x for x in xs if x % 2]
    b = (len(xs), len(od), sum(depth(x) >= 1 for x in od), sum(depth(x) >= 2 for x in od), sum(depth(x) >= 3 for x in od))
    n += 1
    if b != (Kall, Kodd, K1, K2, K3): bad += 1; print('MISMATCH', y, b, (Kall, Kodd, K1, K2, K3)) if bad < 5 else None
print('checked', n, 'vertices, mismatches', bad)
