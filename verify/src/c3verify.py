#!/usr/bin/env python3
"""c3verify.py p G|S file -- recheck c3check output with no shared code: each line's ordering is a permutation of
Z_p minus {0,x,y,z} with the required distinct partial sums, and the lines cover every triple class up to scaling
(zero-sum classes excused in mode S). Prints PASS/FAIL line."""
import sys
p, mode, path = int(sys.argv[1]), sys.argv[2], sys.argv[3]
def canon(T):
    return min(tuple(sorted(u * a % p for a in T)) for u in range(1, p))
need = set()
for x in range(1, p):
    for y in range(x + 1, p):
        for z in range(y + 1, p):
            need.add(canon((x, y, z)))
got = set(); bad = []
for L in open(path):
    head, tail = L.split(':')
    T = tuple(map(int, head.split()))
    if 'NOTFOUND' in tail: bad.append(f'{T} not found'); continue
    o = list(map(int, tail.split()))
    if sorted(o) != sorted(set(range(1, p)) - set(T)): bad.append(f'{T} wrong element set'); continue
    s = 0; seen = {0} if mode == 'S' else set(); ok = True
    for a in o:
        s = (s + a) % p
        if s in seen: ok = False; break
        seen.add(s)
    if not ok: bad.append(f'{T} repeated partial sum'); continue
    got.add(canon(T))
missing = [c for c in need - got if not (mode == 'S' and sum(c) % p == 0)]
zs = sum(1 for c in need if sum(c) % p == 0)
if bad or missing:
    print(f'FAIL p={p} mode={mode}: {len(bad)} bad lines {bad[:3]}, {len(missing)} classes missing {missing[:3]}'); sys.exit(1)
print(f'PASS p={p} mode={mode}: {len(need)} classes, {len(got)} orderings rechecked' + (f', {zs} zero-sum classes excused' if mode == 'S' else ''))
