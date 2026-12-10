# Independent stdlib-Python mimic of the Lean definitions, for cross-checking audit.c on small ranges.
# gpf(n) = max 1 (n.primeFactors.sup id); step(n) = n + n // gpf(n) + 1.
import sys
def gpf(n):
    if n < 2: return 1
    b, p = 1, 2
    while p * p <= n:
        while n % p == 0: b, n = p, n // p
        p += 1
    return max(b, n) if n > 1 else b
def step(n): return n + n // gpf(n) + 1
def it(n, i):
    for _ in range(i): n = step(n)
    return n
def isprime(n): return n >= 2 and gpf(n) == n
N = int(sys.argv[1]) if len(sys.argv) > 1 else 200000
assert step(0) == 1 and step(1) == 3 and step(2) == 4 and it(314, 9) == 421 and it(97, 33) == 421
m1 = m2 = m3 = 0; cA = cB = 0; firstA = []; firstB = []
for n in range(5, N + 1, 6):           # n % 6 == 5
    i = 0
    while not (it(n, i) >= 7 and it(n, i) % 6 in (1, 3)): i += 1
    m1 = max(m1, i)
    y = step(n)
    if y % 12 == 5:
        i = 0
        while it(y, i) % 6 == 5: i += 1
        m3 = max(m3, i)
    if n % 12 == 11:
        i = 0
        while gpf(it(n, i)) % 12 == 1: i += 1
        m2 = max(m2, i)
        p, q = gpf(n), gpf(step(n))
        if p % 12 == 1 and q % 12 == 1 and p < q:
            if isprime(n // p): cA += 1; firstA += [n] if len(firstA) < 5 else []
            else: cB += 1; firstB += [n] if len(firstB) < 5 else []
print(f"python N={N}: R1.H1 max_i={m1}; R1.H1.R1.H1 max_i={m2}; R1.H1.R1.H2 max_i={m3}; "
      f"R1.H1.R1.H1.R1.H1 count={cA} first={firstA}; R1.H1.R1.H1.R1.H2 count={cB} first={firstB}")
