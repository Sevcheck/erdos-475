# Char-0 shadow of Observation 8: integer sets C (distinct, nonzero, sum T != 0),
# internal y not in {0,T}: is y visited by every strong ordering?
import itertools, sys
def strong_visits(C):
    T=sum(C); out=[]
    for pi in itertools.permutations(C):
        s=0; seen={0}; ok=True; internal=[]
        for i,a in enumerate(pi):
            s+=a
            if s in seen: ok=False;break
            seen.add(s)
            if i<len(pi)-1: internal.append(s)
        if ok: out.append(frozenset(internal))
    return out
R=int(sys.argv[1]); tmax=int(sys.argv[2])
vals=[v for v in range(-R,R+1) if v]
for t in range(2,tmax+1):
    nsets=0; forced=[]; nostrong=0
    for C in itertools.combinations(vals,t):
        if sum(C)==0: continue
        # canonical up to sign and positive scaling handled loosely: keep gcd 1, first nonzero sign
        from math import gcd
        g=0
        for c in C: g=gcd(g,abs(c))
        if g!=1: continue
        nsets+=1
        vs=strong_visits(C)
        if not vs: nostrong+=1; continue
        F=frozenset.intersection(*vs)
        if F: forced.append((C,sorted(F)))
    print(f"t={t} R={R}: sets={nsets} no_strong={nostrong} with_forced={len(forced)}")
    for x in forced[:12]: print("   ",x)
