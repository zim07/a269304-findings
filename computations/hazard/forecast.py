# forecast.py k0 : model forecast of live trunks at 1e18 given k0 live at 1e13 (exact coalescent), multipliers 1/3/10.
import sys, math
src = open('hazard.py').read().split('L = lambda')[0]; g = {}; exec(src, g); lam = g['lam']
k0 = float(sys.argv[1]); Lam = sum(lam[j] for j in range(52, 72) if j in lam)
for M in (1, 3, 10, 30):
    u = math.log(k0/(k0-1)) + M*Lam/2; print(f"multiplier x{M}: predicted live trunks at 1e18 = {1/(1-math.exp(-u)):.2f}")
