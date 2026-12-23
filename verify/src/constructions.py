#!/usr/bin/env python3
"""constructions.py -- independent re-implementations of the T13 constructions (complement3/NOTES.md), for the
one-shot #475 verifier. Thomas Sevc's project; written by Claude (Anthropic), collaborators ChatGPT (OpenAI), Gemini (Google).
Shares no code with walecki_pm1.c / thmB_short.py / cover.c.

  thmA  nmax      Theorem A: the displayed sequence  e_2*2, ..., e_{r-1}(r-1), -r, -e_{r-1}(r-1), ..., -e_2*2, r
                  (e_j = (-1)^(r-j), n = 2r+1) is a Graham ordering of Z_n minus {0, 1, -1}, every odd 7 <= n <= nmax.
  thmB  nmax      Theorem B (short route): deleting any edge w of that closed walk leaves a strong ordering of
                  Z_n minus {0, 1, -1, w}; every odd 7 <= n <= nmax, every w. Then, at primes, scaling by u gives every
                  complement {u, -u, w'}: checked directly by scaling for primes p <= nmax//4.
  lemmas pmax     Lemma 1 (window lemma) on primitive-root R-sequencings, every window, primes 7 <= p <= pmax;
                  Lemma 2 (HOS 4.1) on every graceful permutation of length r <= 9.
Prints one PASS/FAIL line."""
import sys, itertools

def graham(seq, n):          # partial sums s_1..s_t distinct
    s = 0; seen = set()
    for a in seq:
        s = (s + a) % n
        if s in seen: return False
        seen.add(s)
    return True

def strong(seq, n):          # 0, s_1..s_t distinct
    s = 0; seen = {0}
    for a in seq:
        s = (s + a) % n
        if s in seen: return False
        seen.add(s)
    return True

def thmA_seq(n):
    r = (n - 1) // 2
    e = lambda j: (-1) ** (r - j)
    return [e(j) * j % n for j in range(2, r)] + [(-r) % n] + [(-e(j) * j) % n for j in range(r - 1, 1, -1)] + [r % n]

def isprime(n): return n > 1 and all(n % d for d in range(2, int(n ** .5) + 1))

def cmd_thmA(nmax):
    bad = 0; cnt = 0
    for n in range(7, nmax + 1, 2):
        q = thmA_seq(n); cnt += 1
        if sorted(q) != sorted(set(range(1, n)) - {1, n - 1}) or not graham(q, n): bad += 1
    return bad, f'Theorem A sequence is a Graham ordering of Z_n minus {{0,1,-1}} for {cnt} odd n in [7,{nmax}]'

def cmd_thmB(nmax):
    bad = 0; cnt = 0
    for n in range(7, nmax + 1, 2):
        q = thmA_seq(n); m = len(q)
        for k in range(m):
            w = q[k]; path = [q[(k + 1 + i) % m] for i in range(m - 1)]; cnt += 1
            if sorted(path) != sorted(set(range(1, n)) - {1, n - 1, w}) or not strong(path, n): bad += 1
    pcnt = 0
    for p in range(7, nmax // 4 + 1):
        if not isprime(p): continue
        q = thmA_seq(p); m = len(q)
        for u in range(1, p):
            for k in range(m):
                w = q[k]; path = [u * q[(k + 1 + i) % m] % p for i in range(m - 1)]; pcnt += 1
                comp = {u % p, (-u) % p, u * w % p}
                if sorted(path) != sorted(set(range(1, p)) - comp) or not strong(path, p): bad += 1
    return bad, f'Theorem B: {cnt} edge deletions over odd n in [7,{nmax}] give strong orderings; {pcnt} scaled complements {{u,-u,w}} at primes <= {nmax//4} checked directly'

def primroot(p):
    for g in range(2, p):
        if all(pow(g, (p - 1) // q, p) != 1 for q in range(2, p) if (p - 1) % q == 0 and isprime(q)): return g

def cmd_lemmas(pmax):
    bad = 0; w3 = w4 = 0
    for p in range(7, pmax + 1):
        if not isprime(p): continue
        g = primroot(p); e = [pow(g, i, p) for i in range(p - 1)]; m = p - 1
        if not graham(e, p): bad += 1
        for j in range(m):
            win3 = {e[j], e[(j + 1) % m], e[(j + 2) % m]}
            rest = [e[(j + 3 + i) % m] for i in range(m - 3)]
            w3 += 1
            if sorted(rest) != sorted(set(range(1, p)) - win3) or not strong(rest, p): bad += 1
            win4 = [e[(j + i) % m] for i in range(4)]
            for c in win4:                       # keep c, put it first (Lemma 1(b))
                rest4 = [c] + [e[(j + 4 + i) % m] for i in range(m - 4)]
                w4 += 1
                if sorted(rest4) != sorted(set(range(1, p)) - (set(win4) - {c})) or not graham(rest4, p): bad += 1
    ng = 0
    for r in range(2, 10):
        n = 2 * r + 1
        for a in itertools.permutations(range(1, r + 1)):
            d = [a[i + 1] - a[i] for i in range(r - 1)]
            if sorted(abs(x) for x in d) != list(range(1, r)): continue
            ng += 1
            R = [x % n for x in d] + [r] + [(-x) % n for x in reversed(d)] + [(-r) % n]
            if sorted(R) != list(range(1, n)) or not graham(R, n): bad += 1
    return bad, f'Lemma 1: {w3} 3-windows (strong) and {w4} 4-window choices (Graham) on primitive-root R-sequencings, primes 7..{pmax}; Lemma 2: all {ng} graceful permutations with r <= 9 give R-sequencings'

if __name__ == '__main__':
    c, v = sys.argv[1], int(sys.argv[2])
    bad, msg = {'thmA': cmd_thmA, 'thmB': cmd_thmB, 'lemmas': cmd_lemmas}[c](v)
    print(('PASS ' if bad == 0 else f'FAIL ({bad} failures) ') + msg); sys.exit(1 if bad else 0)
