#!/usr/bin/env python3
"""Integrity checks for the long #475 runs that keep only logs (p = 37..47 Graham search, size-8 exact search).
Written for the one-shot verifier (Thomas Sevc's project; Claude (Anthropic), with ChatGPT (OpenAI) and Gemini (Google)).
No search here: it recounts what the logs say against formulas that do not depend on the solver.

  necklace  N(n,k) = (1/n) * sum_{d | gcd(n,k)} phi(d) * C(n/d, k/d)   = number of k-subsets of Z_n up to rotation
            (= dilation classes of k-subsets of F_p^*, n = p-1, since F_p^* is cyclic).

Usage:
  loginteg.py runs  solve_runs.txt            -> every 'p=.. orbits=..' line: totals and per-size counts = necklace formula, FAIL=0
  loginteg.py ckpt  checkpoint_pNN.txt[.gz] solve_runs.txt -> every chunk present once, no X (counterexample) line,
                                                 fail=0, badcheck=0, per-size totals = necklace formula = solve_runs line
  loginteg.py size8 logs/m8/                  -> 12 runs, 0 leaves each, levels add up, every witness prime >= 11 run
Exit 0 = PASS, 1 = FAIL. Prints one summary line."""
import sys, gzip, re, os
from math import comb, gcd

def phi(n):
    r, m, d = n, n, 2
    while d * d <= m:
        if m % d == 0:
            while m % d == 0: m //= d
            r -= r // d
        d += 1
    if m > 1: r -= r // m
    return r

def necklace(n, k):
    g = gcd(n, k); s = 0
    for d in range(1, g + 1):
        if g % d == 0: s += phi(d) * comb(n // d, k // d)
    assert s % n == 0
    return s // n

def parse_runs(path):
    out = []; lines = open(path).read().splitlines()
    for i, L in enumerate(lines):
        m = re.match(r'p=(\d+) g=\d+ orbits=(\d+) .*?FAIL=(\d+)(?: badcheck=(\d+))?', L)
        if not m: continue
        p, orb, fail, bad = int(m[1]), int(m[2]), int(m[3]), int(m[4] or 0)
        bys = {}
        if i + 1 < len(lines) and lines[i + 1].startswith('orbits by size:'):
            for tok in lines[i + 1].split(':', 1)[1].split():
                k, v = tok.split(':'); bys[int(k)] = int(v)
        out.append((p, orb, fail, bad, bys, L))
    return out

def cmd_runs(path):
    runs = parse_runs(path); bad = []
    for p, orb, fail, badc, bys, L in runs:
        n = p - 1
        exp = {k: necklace(n, k) for k in range(1, n + 1)}
        if orb != sum(exp.values()): bad.append(f'p={p} total {orb} != necklace {sum(exp.values())}')
        if bys and bys != exp: bad.append(f'p={p} per-size counts differ from necklace formula')
        if not bys: bad.append(f'p={p} no per-size line')
        if fail or badc: bad.append(f'p={p} FAIL={fail} badcheck={badc}')
    ps = sorted({r[0] for r in runs})
    if bad: print('FAIL', '; '.join(bad)); return 1
    print(f'PASS {len(runs)} run lines (p = {",".join(map(str, ps))}): totals and per-size class counts equal the necklace formula; FAIL=0 and badcheck=0 on every line'); return 0

def cmd_ckpt(path, runs_path):
    op = gzip.open if path.endswith('.gz') else open
    head = None; chunks = {}; xlines = []; dup_mismatch = 0; rlines = 0
    with op(path, 'rt') as f:
        for L in f:
            if L.startswith('H '): 
                h = dict(t.split('=') for t in L.split()[1:]); 
                if head and head != h: print('FAIL header changes inside file'); return 1
                head = h
            elif L.startswith('X '): xlines.append(L.strip())
            elif L.startswith('C '):
                v = list(map(int, L.split()[1:])); c = v[0]
                if c in chunks and chunks[c] != v: dup_mismatch += 1
                chunks[c] = v
            elif L.startswith('R '): rlines += 1
    p = int(head['p']); n = p - 1; NCH = int(head['NCH'])
    bad = []
    missing = [c for c in range(NCH) if c not in chunks]
    extra = [c for c in chunks if not 0 <= c < NCH]
    if missing: bad.append(f'{len(missing)} chunks missing (first {missing[:5]})')
    if extra: bad.append(f'{len(extra)} chunk ids out of range')
    if dup_mismatch: bad.append(f'{dup_mismatch} chunks logged twice with different numbers')
    if xlines: bad.append(f'{len(xlines)} X (counterexample) lines: {xlines[:3]}')
    sets = sum(v[1] for v in chunks.values()); dfs = sum(v[4] for v in chunks.values())
    fail = sum(v[5] for v in chunks.values()); badc = sum(v[6] for v in chunks.values())
    bys = [sum(v[8 + k - 1] for v in chunks.values()) for k in range(1, n + 1)]
    exp = [necklace(n, k) for k in range(1, n + 1)]
    if fail or badc: bad.append(f'fail={fail} badcheck={badc}')
    if bys != exp: 
        diff = [(k, bys[k-1], exp[k-1]) for k in range(1, n+1) if bys[k-1] != exp[k-1]]
        bad.append(f'per-size totals differ from necklace formula at sizes {diff[:4]}')
    if sets != sum(exp): bad.append(f'sets {sets} != necklace total {sum(exp)}')
    runs = [r for r in parse_runs(runs_path) if r[0] == p]
    if not runs: bad.append(f'no p={p} line in solve_runs.txt')
    elif runs[-1][1] != sets: bad.append(f'solve_runs total {runs[-1][1]} != checkpoint total {sets}')
    if bad: print('FAIL p=%d: ' % p + '; '.join(bad)); return 1
    print(f'PASS p={p}: all {NCH} chunks present, {sets:,} classes = necklace formula (also per size), '
          f'0 counterexample lines, fail=0, badcheck=0, DFS fallback used {dfs}x, total matches solve_runs.txt ({rlines} run segments)')
    return 0

def cmd_size8(d):
    tbl = open(os.path.join(d, 'size8_all_runs_table.txt')).read().splitlines()
    wp = [q for q in map(int, open(os.path.join(d, "exact_Q_witness_primes.txt")).read().split()) if q > 1]
    runs = {}; bad = []
    for L in tbl:
        name, levels, total, leaves = [x.strip() for x in L.split('|')[:4]]
        lv = list(map(int, levels.split(':')[1].split()))
        tot = int(total.split('=')[1]); lf = re.match(r'leaves=(\d+) real=(\d+)', leaves)
        if sum(lv) != tot: bad.append(f'{name}: levels add to {sum(lv)} not {tot}')
        if int(lf[1]) or int(lf[2]): bad.append(f'{name}: leaves {lf[1]}')
        runs[name] = (tot, lv)
    if 'lv8_q' not in runs: bad.append('no exact (Q) run')
    need = [q for q in wp if q >= 11]   # p <= 7 has fewer than 8 nonzero residues
    for q in need:
        if f'lv8_p{q}' not in runs: bad.append(f'witness prime {q} has no F_p run')
    # Lemma 3' sanity: an F_p search can only lose nodes relative to Q, never gain
    if 'lv8_q' in runs:
        qt = runs['lv8_q'][0]
        for k, (t, lv) in runs.items():
            if t > qt: bad.append(f'{k}: more nodes ({t}) than the Q run ({qt})')
    # exact_Q_summary: every slice line leaves=0
    s = open(os.path.join(d, 'exact_Q_summary.txt')).read()
    nz = [m for m in re.findall(r'leaves=(\d+)', s) if m != '0']
    if nz: bad.append('exact_Q_summary has nonzero leaves')
    if bad: print('FAIL ' + '; '.join(bad)); return 1
    print(f'PASS size 8: Q run {runs["lv8_q"][0]:,} nodes, 0 leaves; witness primes {wp}; F_p runs at {need} all 0 leaves; level counts add up; no F_p run exceeds the Q run')
    return 0

if __name__ == '__main__':
    a = sys.argv[1:]
    if a[0] == 'runs': sys.exit(cmd_runs(a[1]))
    if a[0] == 'ckpt': sys.exit(cmd_ckpt(a[1], a[2]))
    if a[0] == 'size8': sys.exit(cmd_size8(a[1]))
