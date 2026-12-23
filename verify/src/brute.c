/* brute.c -- independent brute-force checks at small primes for the one-shot #475 verifier.
   Thomas Sevc's project; written by Claude (Anthropic), collaborators ChatGPT (OpenAI) and Gemini (Google).
   No symmetry reduction, no linear algebra: plain depth-first search over orderings.
   Strong ordering of C: 0, t_1, ..., t_m pairwise distinct (t_i partial sums).
   Usage:
     brute forced p m     For every m-subset C of F_p^* with T = sum C != 0 and every y not in {0, T}: is there a
                          strong ordering of C whose internal vertices t_1..t_{m-1} avoid y?  Prints each failure
                          (C, y) and checks it has the form C = {x, 2x, -x}, y = x.  Summary line at the end.
     brute startany p kmax For every B, |B| <= kmax, sum B != 0, and every b in B with b != sum B:
                          is there a strong ordering of B starting with b?  (Corollary B form.)  */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
static int p, m, el[64];
static int dfs(int d, int s, uint64_t vis, uint64_t used, int y, int last_internal) {
  if (d == m) return 1;
  for (int i = 0; i < m; i++) if (!(used >> i & 1)) {
    int ns = (s + el[i]) % p;
    if (vis >> ns & 1) continue;
    if (d < m - 1 && ns == y) continue;            /* internal vertex must avoid y */
    if (dfs(d + 1, ns, vis | 1ULL << ns, used | 1ULL << i, y, last_internal)) return 1;
  }
  return 0;
}
static int next_comb(int *c, int k, int n) { /* c strictly increasing in 1..n */
  int i = k - 1; while (i >= 0 && c[i] == n - k + 1 + i) i--; if (i < 0) return 0;
  c[i]++; for (int j = i + 1; j < k; j++) c[j] = c[j - 1] + 1; return 1;
}
int main(int argc, char **argv) {
  if (argc < 4) { fprintf(stderr, "usage: brute forced p m | brute startany p kmax\n"); return 2; }
  p = atoi(argv[2]);
  if (argv[1][0] == 'f') {
    m = atoi(argv[3]); int c[64]; for (int i = 0; i < m; i++) c[i] = i + 1;
    long sets = 0, cases = 0, fails = 0, shaped = 0;
    do {
      int T = 0; for (int i = 0; i < m; i++) { el[i] = c[i]; T = (T + c[i]) % p; }
      if (T == 0) continue; sets++;
      for (int y = 1; y < p; y++) { if (y == T) continue; cases++;
        if (!dfs(0, 0, 1ULL, 0, y, 0)) { fails++;
          int ok = 0; /* shape {x, 2x, -x} with y = x */
          if (m == 3) { int x = y, s2 = 2 * y % p, mx = (p - y) % p; int h[3] = {0,0,0};
            for (int i = 0; i < 3; i++) { if (el[i] == x) h[0] = 1; if (el[i] == s2) h[1] = 1; if (el[i] == mx) h[2] = 1; }
            ok = h[0] && h[1] && h[2]; }
          shaped += ok;
          if (!ok) { printf("UNEXPECTED forced vertex p=%d C={", p); for (int i = 0; i < m; i++) printf("%d%s", el[i], i < m - 1 ? "," : ""); printf("} y=%d\n", y); }
        }
      }
    } while (next_comb(c, m, p - 1));
    printf("forced p=%d m=%d sets(sum!=0)=%ld cases=%ld forced=%ld of_shape_{x,2x,-x},y=x=%ld unexpected=%ld\n", p, m, sets, cases, fails, shaped, fails - shaped);
    return fails - shaped ? 1 : 0;
  } else {
    int kmax = atoi(argv[3]); long cases = 0, bad = 0, sets = 0;
    for (int k = 1; k <= kmax && k <= p - 1; k++) {
      int c[64]; for (int i = 0; i < k; i++) c[i] = i + 1;
      do {
        int T = 0; for (int i = 0; i < k; i++) T = (T + c[i]) % p;
        if (T == 0) continue; sets++;
        for (int j = 0; j < k; j++) { int b = c[j]; if (b == T) continue; cases++;
          m = 0; for (int i = 0; i < k; i++) if (i != j) el[m++] = c[i];
          /* strong ordering of B starting with b: 0, b, b + t_1', ... distinct, i.e. walk from b avoiding 0 and b */
          uint64_t vis = 1ULL | 1ULL << b;
          int ok = dfs(0, b, vis, 0, -1, 0);
          if (!ok) { bad++; printf("FAIL startany p=%d k=%d b=%d\n", p, k, b); }
        }
      } while (next_comb(c, k, p - 1));
    }
    printf("startany p=%d |B|<=%d sets(sum!=0)=%ld cases(B,b)=%ld failures=%ld\n", p, kmax, sets, cases, bad);
    return bad ? 1 : 0;
  }
}
