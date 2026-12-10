# Combine trap_*.log (range 1..1e8) into one summary; writes results_trap_1e8.txt
import re, glob, collections
tot = collections.defaultdict(int); mx = {}; hist = {'R1.H1': collections.Counter(), 'R1.H1.R1.H1': collections.Counter()}; nf = 0
for f in sorted(glob.glob('logs/trap_*.log')):
    for line in open(f):
        if 'NOTFOUND' in line: nf += 1
        m = re.match(r'(R1\.H1(?:\.R1\.H1(?:\.R1\.H[12])?|\.R1\.H2)?)[: ].*?(?:starts|y\'s\(with pre n in range\)|antecedent-satisfying n)=(\d+).*?max_i=(\d+) at (?:n|y)=(\d+)', line)
        if m:
            k = m.group(1); tot[k] += int(m.group(2)); i, w = int(m.group(3)), int(m.group(4))
            if k not in mx or i > mx[k][0]: mx[k] = (i, w)
        m = re.match(r'(R1\.H1(?:\.R1\.H1)?) hist:(.*)', line)
        if m:
            for kv in m.group(2).split(): a, b = kv.split(':'); hist[m.group(1)][int(a)] += int(b)
out = [f'NOTFOUND lines (no witness within 200 steps): {nf}']
for k in sorted(tot): out.append(f'{k}: count={tot[k]} max_i={mx[k][0]} at {mx[k][1]}')
for k, h in hist.items(): out.append(f'{k} histogram of least i: ' + ' '.join(f'{a}:{h[a]}' for a in sorted(h)))
open('results_trap_1e8.txt', 'w').write('\n'.join(out) + '\n'); print('\n'.join(out))
