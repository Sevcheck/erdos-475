# check the explicit family window claims in NOTES section 6 for several primes
def wins(e,k):
    m=len(e); return [tuple(e[(i+j)%m] for j in range(k)) for i in range(m)]
def canon(T,p):
    best=None
    for x in T:
        m=pow(x,p-2,p); v=tuple(sorted(t*m%p for t in T))
        if best is None or v<best: best=v
    return best
def lemma2(alpha,p):
    r=len(alpha); d=[alpha[i+1]-alpha[i] for i in range(r-1)]
    return [x%p for x in d]+[r]+[(-x)%p for x in reversed(d)]+[(-r)%p]
def isR(e,p):
    s=0;seen=set()
    for x in e:
        s=(s+x)%p
        if s in seen: return False
        seen.add(s)
    return sorted(e)==list(range(1,p))
bad=0
for p in [11,13,17,19,23,29,31,37,41,43,101,103,1009]:
    r=(p-1)//2
    lo,hi=1,r; W=[]
    for i in range(r): W.append(lo if i%2==0 else hi); lo+= (i%2==0); hi-= (i%2==1)
    eW=lemma2(W,p); assert isR(eW,p)
    S=set(canon(w,p) for w in wins(eW,3))
    for i in range(1,r-2,2):   # i odd: window (d_i,d_{i+1},d_{i+2}) claimed {u,1-u,u-2}, u=r-i
        u=r-i
        if canon(((u)%p,(1-u)%p,(u-2)%p),p) not in S: bad+=1; print("walecki fail",p,i)
    # central zigzag
    m=r//2+1; Z=[m]
    for k in range(1,r):
        nxt=Z[-1]+k if k%2==1 else Z[-1]-k
        Z.append(nxt)
    if sorted(Z)!=list(range(1,r+1)):
        m=(r+1)//2; Z=[m]
        for k in range(1,r): Z.append(Z[-1]+k if k%2==1 else Z[-1]-k)
    assert sorted(Z)==list(range(1,r+1)),(p,Z)
    eZ=lemma2(Z,p); assert isR(eZ,p)
    S=set(canon(w,p) for w in wins(eZ,3))
    for k in range(1,r-2):
        if canon((k%p,(-(k+1))%p,(k+2)%p),p) not in S: bad+=1; print("zigzag fail",p,k)
    # primitive root
    for g in range(2,p):
        if len({pow(g,i,p) for i in range(p-1)})==p-1: break
    eg=[pow(g,i,p) for i in range(p-1)]; assert isR(eg,p)
print("family checks done, failures:",bad)
