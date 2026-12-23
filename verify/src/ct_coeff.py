# C_t = coefficient of (x_1...x_t)^(t-1) in
#   f = prod_{1<=i<j<=t} (x_j - x_i) * prod_{1<=i<j<=t} (x_{i+1}+...+x_j)
# (polynomial as reconstructed from the relayed text; total degree t(t-1)).
# Combinatorial Nullstellensatz coefficient formula on S_i = {0..t-1}:
#   C_t = sum_{c in S^t} f(c) / prod_i w(c_i),  w(c) = prod_{s != c} (c - s).
# f vanishes unless the c_i are distinct (Vandermonde), so the sum runs over the t!
# permutations of {0..t-1}, and prod_i w(c_i) is then the same constant W.
import itertools, math, sys
from fractions import Fraction
def f(c):
    t=len(c); v=1
    for i in range(t):
        for j in range(i+1,t):
            v*= (c[j]-c[i])
    pre=[0]
    for x in c: pre.append(pre[-1]+x)
    for i in range(1,t+1):
        for j in range(i+1,t+1):
            v*= (pre[j]-pre[i])
    return v
def Ct(t):
    W=1
    for c in range(t):
        W*= math.prod(c-s for s in range(t) if s!=c)
    S=sum(f(c) for c in itertools.permutations(range(t)))
    return Fraction(S,W)
def Ct_expand(t):  # direct check with sympy for small t
    import sympy as sp
    xs=sp.symbols('x1:%d'%(t+1))
    F=sp.Integer(1)
    for i in range(t):
        for j in range(i+1,t): F*= (xs[j]-xs[i])
    for i in range(1,t):
        for j in range(i+1,t+1): F*= sum(xs[i:j])
    P=sp.Poly(sp.expand(F),*xs)
    return P.coeff_monomial(sp.Mul(*[x**(t-1) for x in xs]))
for t in range(2,int(sys.argv[1])+1):
    print("t=%d C_t=%s"%(t,Ct(t)),flush=True)
try:
    for t in (2,3,4):
        print("sympy expand check t=%d: %s"%(t,Ct_expand(t)))
except ImportError:
    print("sympy not available")
