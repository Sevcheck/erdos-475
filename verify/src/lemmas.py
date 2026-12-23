import itertools, random
def sums(seq,p):
    s=0; out=[]
    for x in seq: s=(s+x)%p; out.append(s)
    return out
def valid(seq,p): S=sums(seq,p); return len(set(S))==len(S)
def strong(seq,p): S=[0]+sums(seq,p); return len(set(S))==len(S)
def orders(B,p,kind):
    f=valid if kind=='w' else strong
    return [t for t in itertools.permutations(B) if f(t,p)]
res={}
# Lemma 3: zero-sum valid orderings closed under rotation; Lemma 4 absorption construction; Lemma S1 two-point certificate (strong insertion)
rot_bad=absorb_bad=absorb_tests=0; s1_bad=s1_tests=0; nec_bad=0
for p in [5,7,11,13]:
    el=range(1,p)
    for k in range(2,7):
        for A in itertools.combinations(el,k):
            T=sum(A)%p
            if T==0:
                V=orders(A,p,'w')
                for s in V:
                    for r in range(k):
                        if not valid(s[r:]+s[:r],p): rot_bad+=1
                if V:
                    s=V[0]; S0=[0]+sums(s,p)[:-1]
                    for x in el:
                        if x in A: continue
                        absorb_tests+=1
                        ok=False
                        for r in range(k):
                            rs=s[r:]+s[:r]
                            if valid(rs+(x,),p): ok=True;break
                        if not ok: absorb_bad+=1
            else:
                # strong insertion: B=A, b in A, b!=T, C=A\b
                for b in A:
                    if b==T: continue
                    C=tuple(x for x in A if x!=b)
                    for rho in orders(C,p,'s'):
                        W=[0]+sums(rho,p)
                        adm=any(strong(rho[:j]+(b,)+rho[j:],p) for j in range(len(rho)+1))
                        if (-b)%p not in W or T not in W:
                            s1_tests+=1
                            if not adm: s1_bad+=1
                        if (-b)%p in W and T in W and W.index(T)<=W.index((-b)%p) and adm: nec_bad+=1
print("rotation-closure failures",rot_bad)
print("absorption: tests",absorb_tests,"failures",absorb_bad)
print("strong insertion, avoid -b or avoid sum: tests",s1_tests,"non-admitting",s1_bad)
print("strong insertion, visits sum before -b yet admits:",nec_bad)
