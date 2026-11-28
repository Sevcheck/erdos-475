# Erdős Problem #475 (Graham's rearrangement conjecture): exhaustive check for primes p ≤ 37

Done by Thomas Sevc in collaboration with Claude (Anthropic).

## The problem

Let p be a prime and let A be a nonempty set of nonzero residues mod p, |A| = t. Is there an ordering
a_1, ..., a_t of A such that the partial sums

    s_m = a_1 + ... + a_m   (m = 1, ..., t)

are pairwise distinct mod p? (The empty sum s_0 = 0 is not counted, so one s_m may equal 0.)
Such an ordering is called *valid*. Problem page: https://www.erdosproblems.com/475

## Status in the literature (as read on 28 November 2026)

Proved in these ranges:

- |A| ≤ 12, and p − 3 ≤ |A| ≤ p − 1 (see the references on the problem page).
- Small sets, all large p: Kravitz, *Rearranging small sets for distinct partial sums*, INTEGERS 24 (2024) A113,
  arXiv:2407.01835 (|A| ≤ log p / log log p); Bedert and Kravitz, arXiv:2409.07403 (|A| ≤ exp(c (log p)^{1/4})).
  The problem page also cites Costa and Della Fiore (2026) for exponent 1/3; we did not check that paper.
- Medium sets: Pham and Sauermann, *On Graham's rearrangement conjecture*, arXiv:2602.15797 (C_α ≤ |A| ≤ p^{1−α}).
- Dense sets: Bedert, Bucić, Kravitz, Montgomery and Müyesser, arXiv:2508.18254, Theorem 1.4 (|A| ≥ |G|^{1−c} in any
  finite group G), improving Müyesser and Pokrovskiy, *A random Hall–Paige conjecture*, Invent. Math. 240 (2025),
  arXiv:2204.09666 (|A| ≥ (1 − o(1))p).

Together these settle the problem for all sufficiently large primes p. None of these papers states an explicit
threshold: each depends on constants that are shown to exist but not computed (for example, Pham and Sauermann,
Section 5, need C_α ≥ (D+1)·2^D·D^{14D²} with D = ⌈3/α⌉, plus a condition on non-explicit constants C_1, C_D).
So the problem is open for all primes below an unknown cutoff, and is a finite check in principle.

We found no published computer verification covering *every* subset for a range of primes (we searched the problem
page and its comments, the papers above, and arXiv:2610.34424, 2608.10015, 2610.40712, 2602.19989).
Unpublished checks may exist.

## Result

For every prime p ≤ 37, every nonempty subset of the nonzero residues mod p has a valid ordering. All sizes
1 ≤ t ≤ p − 1 were checked, including the sizes already covered by the theorems above. No counterexample was found.

| p | nonempty subsets | dilation classes checked | search time (4 cores) | certificate |
|---|---:|---:|---:|---|
| 3 | 3 | 2 | < 0.1 s | in repo |
| 5 | 15 | 5 | < 0.1 s | in repo |
| 7 | 63 | 13 | < 0.1 s | in repo |
| 11 | 1,023 | 107 | < 0.1 s | in repo |
| 13 | 4,095 | 351 | < 0.1 s | in repo |
| 17 | 65,535 | 4,115 | < 0.1 s | in repo |
| 19 | 262,143 | 14,601 | < 0.1 s | in repo |
| 23 | 4,194,303 | 190,745 | 0.1 s | in repo |
| 29 | 268,435,455 | 9,587,579 | 9.9 s | release asset (105 MB) |
| 31 | 1,073,741,823 | 35,792,567 | 40.9 s | release asset (426 MB) |
| 37 | 68,719,476,735 | 1,908,881,899 | 2,858.9 s | **none** (log only) |

The number of dilation classes equals the number of binary necklaces of length p − 1, minus the empty one,
which is a check that the symmetry reduction enumerates every class exactly once.

**Limits.** p = 37 has no certificate: one ordering per class would be over 20 GB compressed, so that result rests
on the solver's log (logs/solve_runs.txt) and can only be confirmed by rerunning the search (about 48 minutes on
4 cores). Primes from 41 up to the unknown cutoff are unchecked; p = 41 would take roughly 14 hours on the same
machine. This work does not settle the problem.

## Method

**Symmetry.** If a_1, ..., a_t is a valid ordering of A, then c·a_1, ..., c·a_t is a valid ordering of cA for any
nonzero c (multiplying by c is a bijection mod p). So one set per class {cA} suffices. Writing each nonzero residue
as g^i for a primitive root g, a set becomes a (p − 1)-bit mask and multiplication by g becomes cyclic rotation, so
each class is represented once by the mask that is smallest among its rotations.

**Search (code/solve.c).** For each class representative: randomized greedy construction with restarts (deterministic
seeds, up to 2000 attempts), then exhaustive depth-first search if all attempts fail. The exhaustive fallback was
never needed for any p ≤ 37; the most restarts needed was 581 (at p = 37). A set with no valid ordering would be
reported as a counterexample.

**Independent search (code/verify.c).** Written separately: no symmetry reduction (every subset of {1, ..., p − 1}
as integers), a different heuristic and random generator, and every ordering re-checked from scratch.
Run for p ≤ 23 (4,194,303 subsets at p = 23); all pass.

**Certificate check (code/check_certs.c, code/check_certs.py).** No search at all. Reads the saved orderings,
checks each one is valid (distinct nonzero residues, distinct partial sums), then marks every dilate cA and
confirms that all 2^(p−1) − 1 nonempty subsets are covered. Tested to report FAIL on a file with one line deleted
and on an invalid ordering.

## Certificate format

`orderings_pN.txt.gz`: gzip text, one line per dilation class, giving that set's valid ordering as residues in
1..p−1 separated by spaces. Written by code/solve_emit.c (the same search as solve.c, with output enabled).
The p = 29 and 31 files are too big for a repository file, so they are attached to the
[v1.0 release](https://github.com/Sevcheck/erdos-475/releases/tag/v1.0) instead.
SHA-256 sums: SHA256SUMS (files in this repository) and the release's SHA256SUMS (p = 29 and 31 assets).
Check with `sha256sum -c SHA256SUMS`.

## Rerun

Requires gcc and gzip (Linux or macOS).

    gcc -O2 -o check_certs code/check_certs.c
    for p in 3 5 7 11 13 17 19 23; do zcat certificates/orderings_p$p.txt.gz | ./check_certs $p; done
    # after downloading the release assets from the v1.0 release:
    zcat orderings_p29.txt.gz | ./check_certs 29
    zcat orderings_p31.txt.gz | ./check_certs 31      # needs about 130 MB of memory
    # Python version (slow; fine for p <= 23):
    zcat certificates/orderings_p23.txt.gz > p23.txt && python3 code/check_certs.py 23 p23.txt

Each line should end in `PASS`. To rerun the searches:

    gcc -O3 -march=native -pthread -o solve code/solve.c
    gcc -O3 -march=native -pthread -o verify code/verify.c
    gcc -O3 -march=native -pthread -o solve_emit code/solve_emit.c
    ./solve 37 4                                # p = 37 on 4 threads; prints FAIL=0 if no counterexample
    ./verify 23 4
    ./solve_emit 31 2 orderings_p31.txt all     # regenerate a certificate file

On macOS, use `gzcat` in place of `zcat` if needed.

## License

MIT (see LICENSE).
