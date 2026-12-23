# Signed-count (antisymmetrization) form of the polynomial method.
#  W_m(a)   = sum_pi sgn(pi) * V(0, s_1..s_m)             (strong, plain)   -> proved 0 for m>=2
#  G_t(a)   = sum_pi sgn(pi) * V(s_1..s_t)                (weak = old C_t)  -> proved 0 for t>=3
#  Phi_m(a) = sum_pi sgn(pi) * a_pi(1) * V(0, s_1..s_m)  = c_m * V(a) * e1(a) * prod(a)
# V(z_0..z_r) = prod_{i<j} (z_j - z_i).  Integers recovered by CRT over several primes.
import itertools, random, sys
def factorint(n):
    f={};d=2
    while d*d<=n and d<10**6:
        while n%d==0: f[d]=f.get(d,0)+1; n//=d
        d+=1 if d==2 else 2
    if n>1: f[n]=f.get(n,0)+1
    return f
def sgn(pi):
    s=1; pi=list(pi)
    for i in range(len(pi)):
        while pi[i]!=i:
            j=pi[i]; pi[i],pi[j]=pi[j],pi[i]; s=-s
    return s
def V(z,q):
    r=1
    for i in range(len(z)):
        for j in range(i+1,len(z)): r=r*(z[j]-z[i])%q
    return r
def sums(a,q,zero):
    s=0; out=[0] if zero else []
    for x in a: s=(s+x)%q; out.append(s)
    return out
def alt(m,q,a,kind):
    tot=0
    for pi in itertools.permutations(range(m)):
        b=[a[i] for i in pi]
        if kind=='W': val=V(sums(b,q,True),q)
        elif kind=='G': val=V(sums(b,q,False),q)
        else: val=b[0]*V(sums(b,q,True),q)%q
        tot=(tot+sgn(pi)*val)%q
    return tot
def isprime(n):
    if n<2: return False
    for p in [2,3,5,7,11,13,17,19,23,29,31,37]:
        if n%p==0: return n==p
    d=n-1;r=0
    while d%2==0: d//=2;r+=1
    for a in [2,3,5,7,11,13,17,19,23,29,31,37]:
        x=pow(a,d,n)
        if x in (1,n-1): continue
        for _ in range(r-1):
            x=x*x%n
            if x==n-1: break
        else: return False
    return True
primes=[];c=(1<<61)
while len(primes)<8:
    c-=1
    if isprime(c): primes.append(c)
def crt(rs,ms):
    x=0;M=1
    for r,mm in zip(rs,ms):
        t=((r-x)*pow(M,-1,mm))%mm; x+=M*t; M*=mm
    return x if x<=M//2 else x-M
for m in range(2,int(sys.argv[1])+1):
    W=[];G=[];C=[]
    for q in primes:
        a=random.sample(range(1,10**9),m)
        W.append(alt(m,q,a,'W')); G.append(alt(m,q,a,'G'))
        e1=sum(a)%q; pa=1
        for x in a: pa=pa*x%q
        den=V(a,q)*e1*pa%q
        C.append(alt(m,q,a,'P')*pow(den,-1,q)%q)
    c=crt(C,primes)
    print(f"m={m}: Alt[V(0,s)] zero at random points: {all(w==0 for w in W)};  Alt[V(s)] (old C_t) zero: {all(g==0 for g in G)};  c_m = {c}  factors: {factorint(abs(c)) if c else 0}", flush=True)
