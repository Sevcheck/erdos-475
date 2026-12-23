import itertools, sys
def sums(seq,p):
    s=0; out=[]
    for x in seq: s=(s+x)%p; out.append(s)
    return out
def valid(seq,p):
    S=sums(seq,p); return len(set(S))==len(S)
def strong(seq,p):
    S=[0]+sums(seq,p); return len(set(S))==len(S)
def blocked_formula(tau,a,p,j):
    S=sums(tau,p); m=len(tau)
    if j==0: return 0 in S
    s=[None]+S
    return any((s[u]-s[v])%p==a%p for u in range(1,j+1) for v in range(j,m+1))
bad=0; tests=0
for p in [5,7,11]:
    el=range(1,p)
    for m in range(1,6 if p<11 else 6):
        for B in itertools.combinations(el,m):
            for tau in itertools.permutations(B):
                if not valid(tau,p): continue
                for a in el:
                    if a in B: continue
                    for j in range(m+1):
                        direct = not valid(tau[:j]+(a,)+tau[j:],p)
                        tests+=1
                        if direct!=blocked_formula(tau,a,p,j): bad+=1
print("obstruction formula tests",tests,"mismatches",bad)
p=7; tau=(3,4,2)
print("example sums",sums(tau,p),"blocked at",[j for j in range(4) if not valid(tau[:j]+(1,)+tau[j:],p)])
print("(1,3,2,4) valid:",valid((1,3,2,4),p),sums((1,3,2,4),p))
# cheap obstruction lemma: tau valid of B, first elt = sum(B)+a, has zero partial sum => blocked everywhere
cnt=0;bad=0;full=0;fullcheap=0
for p in [5,7,11,13]:
    el=range(1,p)
    for m in range(2,6):
        for B in itertools.combinations(el,m):
            for tau in itertools.permutations(B):
                if not valid(tau,p): continue
                for a in el:
                    if a in B: continue
                    fb=all(not valid(tau[:j]+(a,)+tau[j:],p) for j in range(m+1))
                    cheap = tau[0]==(sum(B)+a)%p and 0 in sums(tau,p)
                    if cheap:
                        cnt+=1
                        if not fb: bad+=1
                    if fb:
                        full+=1; fullcheap+=cheap
print("cheap-obstruction instances",cnt,"failures",bad,"| full blocks",full,"of which cheap",fullcheap)
