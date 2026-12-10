# Independent check (different code path than pair.c): orbits of 1 and 336798560 up to L,
# gpf via trial division by small primes + Miller-Rabin + Pollard-Brent; report clocks at L and intersection.
import sys, math, random
L=int(sys.argv[1])
def is_prime(n):
    if n<2: return False
    for p in (2,3,5,7,11,13,17,19,23,29,31,37):
        if n%p==0: return n==p
    d=n-1; s=0
    while d%2==0: d//=2; s+=1
    for a in (2,3,5,7,11,13,17,19,23,29,31,37):
        x=pow(a,d,n)
        if x in (1,n-1): continue
        for _ in range(s-1):
            x=x*x%n
            if x==n-1: break
        else: return False
    return True
def brent(n):
    if n%2==0: return 2
    while True:
        y,c,m=random.randrange(1,n),random.randrange(1,n),128
        g=r=q=1
        while g==1:
            x=y
            for _ in range(r): y=(y*y+c)%n
            k=0
            while k<r and g==1:
                ys=y
                for _ in range(min(m,r-k)):
                    y=(y*y+c)%n; q=q*abs(x-y)%n
                g=math.gcd(q,n); k+=m
            r*=2
        if g==n:
            g=1
            while g==1:
                ys=(ys*ys+c)%n; g=math.gcd(abs(x-ys),n)
        if g!=n: return g
def gpf_big(n):
    if n==1: return 1
    if is_prime(n): return n
    d=brent(n); return max(gpf_big(d),gpf_big(n//d))
def gpf(n):
    best=1
    for p in range(2,200):
        while n%p==0: best=p; n//=p
    return max(best,gpf_big(n)) if n>1 else best
def orbit(a):
    out=[]; x=a
    while x<=L: out.append(x); x=x+x//gpf(x)+1
    return out
A=orbit(1); B=orbit(336798560)
print("L",L,"clock(1)",len(A),"clock(336798560)",len(B),"common",len(set(A)&set(B)))
