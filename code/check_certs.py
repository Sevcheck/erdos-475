"""Independent checker for Erdos #475 certificates (no C code, no primitive roots).
For prime p, reads a file with one ordering per line. Checks:
 1. each line is distinct nonzero residues mod p whose partial sums s_1..s_t are pairwise distinct;
 2. coverage: the lines, together with every dilation c*A (c = 1..p-1), hit every nonempty subset of {1..p-1}.
Since c*A is valid whenever A is (multiply the ordering by c), 1+2 prove the claim for p."""
import sys
p = int(sys.argv[1]); path = sys.argv[2]
covered = set(); lines = 0
for line in open(path):
    o = [int(x) for x in line.split()]
    assert o and all(1 <= x < p for x in o) and len(set(o)) == len(o), line
    sums, s = set(), 0
    for x in o:
        s = (s + x) % p
        assert s not in sums, ("repeated partial sum", line)
        sums.add(s)
    lines += 1
    for c in range(1, p):
        m = 0
        for x in o:
            m |= 1 << ((c * x) % p - 1)
        covered.add(m)
need = 2 ** (p - 1) - 1
assert len(covered) == need and min(covered) >= 1 and max(covered) < 2 ** (p - 1), (len(covered), need)
print(f"p={p}: {lines} orderings valid; they cover all {need} nonempty subsets of F_{p}^*")
