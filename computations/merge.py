# For starts 1..N, follow orbits; union-find merging by walking all orbits up to cutoff M.
import sys
N=int(sys.argv[1]); M=int(sys.argv[2])
# sieve gpf up to M
gpf=list(range(M+1))
gpf=[0]*(M+1)
for p in range(2,M+1):
    if gpf[p]==0:
        for q in range(p,M+1,p): gpf[q]=p
gpf[1]=1
def step(n): return n+n//gpf[n]+1
# label each number <= M by the orbit class of the smallest start that reaches it
label=[0]*(M+2)
classes=0
roots=[]
for s in range(1,N+1):
    if label[s]: continue
    # new start: walk until hitting labeled or exceeding M
    path=[]; x=s
    while x<=M and not label[x]:
        path.append(x); x=step(x)
    if x<=M: c=label[x]
    else:
        classes+=1; c=classes; roots.append(s)
    for y in path: label[y]=c
print("classes surviving to cutoff",M,":",classes)
print("first roots:",roots[:40])
