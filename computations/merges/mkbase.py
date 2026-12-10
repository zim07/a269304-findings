# mkbase.py CHUNK NCHUNK CNT : matched baseline for every distinct established merge vertex (R = v/max(s1,s2) >= 3)
# found in logs/fm_*.txt: CNT uniform random odd y in [0.97 v, 1.03 v] (feat s: all sibling pairs of odd non-leaves).
# Output: logs/bl_<CHUNK>.txt with a line "B v" before each window's feat output. Seeds are v (reproducible).
import sys, glob, subprocess, os
os.chdir(os.path.dirname(os.path.abspath(__file__)))
chunk, nch, cnt = int(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3])
vs = set()
for fn in glob.glob('logs/fm_*.txt'):
    for line in open(fn):
        if not line.startswith('P '): continue
        t = line.split(); v = int(t[1]); s1, s2 = int(t[51]), int(t[52])
        if v >= 3 * max(s1, s2): vs.add(v)
vs = sorted(vs)[chunk::nch]
with open(f'logs/bl_{chunk}.txt', 'w') as out:
    for v in vs:
        r = subprocess.run(['./feat', 's', str(int(v * 0.97)), str(int(v * 1.03)), str(cnt), str(v)], capture_output=True, text=True)
        out.write(f'B {v}\n'); out.write(''.join(l + '\n' for l in r.stdout.splitlines() if l[:2] in ('Y ', 'P ')))
print(f'chunk {chunk}: {len(vs)} windows')
