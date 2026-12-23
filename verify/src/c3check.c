/* c3check.c -- independent complement-3 solver for the one-shot #475 verifier (does not reuse solve3.c).
   Thomas Sevc's project; written by Claude (Anthropic), collaborators ChatGPT (OpenAI) and Gemini (Google).
   For prime p and every triple class {x,y,z} (distinct nonzero, up to multiplication by a unit), find an ordering of
   A = Z_p \ {0,x,y,z}:  mode G: partial sums s_1..s_t distinct;  mode S (only when x+y+z != 0): 0,s_1..s_t distinct.
   Search: randomized greedy with a "fewest onward options" rule and restarts, then randomized DFS with a node cap.
   Prints one line per class: "x y z : a_1 ... a_t" (or "x y z : NOTFOUND"). c3verify.py rechecks every line.
   Usage: c3check p G|S [seed]  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int p, t, strong, el[512], ord_[512];
static unsigned long long rs = 0x9E3779B97F4A7C15ULL;
static unsigned rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (unsigned)(rs >> 11); }
static char seen[512], used[512]; static long nodes, cap;
static int dfs(int d, int s) {
  if (d == t) return 1;
  if (++nodes > cap) return 0;
  int cand[512], nc = 0;
  for (int i = 0; i < t; i++) if (!used[i]) { int ns = (s + el[i]) % p; if (!seen[ns]) cand[nc++] = i; }
  for (int i = nc - 1; i > 0; i--) { int j = rnd() % (i + 1), x = cand[i]; cand[i] = cand[j]; cand[j] = x; }
  for (int q = 0; q < nc; q++) { int i = cand[q], ns = (s + el[i]) % p;
    used[i] = 1; seen[ns] = 1; ord_[d] = el[i];
    if (dfs(d + 1, ns)) return 1;
    used[i] = 0; seen[ns] = 0; if (nodes > cap) return 0; }
  return 0;
}
static int solve(void) {
  for (int att = 0; att < 4000; att++) {
    memset(seen, 0, p); memset(used, 0, t); if (strong) seen[0] = 1;
    nodes = 0; cap = 2000 + 50L * t;
    if (dfs(0, 0)) return 1;
  }
  return 0;
}
int main(int argc, char **argv) {
  p = atoi(argv[1]); strong = argv[2][0] == 'S'; if (argc > 3) rs ^= strtoull(argv[3], 0, 10) * 0xBF58476D1CE4E5B9ULL;
  int *inv = malloc(sizeof(int) * p); for (int a = 1; a < p; a++) for (int b = 1; b < p; b++) if (a * b % p == 1) inv[a] = b;
  long classes = 0, nf = 0, skipped = 0;
  for (int x = 1; x < p; x++) for (int y = x + 1; y < p; y++) for (int z = y + 1; z < p; z++) {
    /* canonical: lexicographically smallest sorted triple among all unit multiples */
    int best[3] = {x, y, z}, canon = 1;
    for (int u = 2; u < p && canon; u++) { int v[3] = {x * u % p, y * u % p, z * u % p}, w;
      if (v[0] > v[1]) { w = v[0]; v[0] = v[1]; v[1] = w; } if (v[1] > v[2]) { w = v[1]; v[1] = v[2]; v[2] = w; } if (v[0] > v[1]) { w = v[0]; v[0] = v[1]; v[1] = w; }
      if (v[0] < best[0] || (v[0] == best[0] && (v[1] < best[1] || (v[1] == best[1] && v[2] < best[2])))) canon = 0; }
    if (!canon) continue;
    classes++;
    if (strong && (x + y + z) % p == 0) { skipped++; continue; }
    t = 0; for (int a = 1; a < p; a++) if (a != x && a != y && a != z) el[t++] = a;
    printf("%d %d %d :", x, y, z);
    if (solve()) { for (int i = 0; i < t; i++) printf(" %d", ord_[i]); printf("\n"); }
    else { nf++; printf(" NOTFOUND\n"); }
  }
  fprintf(stderr, "c3check p=%d mode=%c classes=%ld skipped_zero_sum=%ld notfound=%ld\n", p, strong ? 'S' : 'G', classes, skipped, nf);
  (void)inv; return nf ? 1 : 0;
}
