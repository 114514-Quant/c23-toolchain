// FEATURES: lang.prog.numeric lang.expr.arith lang.expr.relational lang.expr.logical
// FEATURES: lang.stmt.for lang.stmt.if lang.decl.array-declarator lang.init.designated
// FEATURES: lang.expr.subscript lang.expr.conditional lang.expr.compound-assign
// EXIT: 0
// ORACLE: any
/* 0/1 knapsack by dynamic programming: 14 items, capacity 60.  Prints the
 * optimum value, the chosen item set and the total weight; the optimum is
 * verified against exhaustive enumeration (2^14 subsets). */
#include <stdio.h>

#define N 14
#define CAP 60

static int weight[N] = {3, 14, 6, 8, 2, 11, 9, 5, 13, 7, 4, 10, 12, 1};
static int value[N] = {7, 31, 14, 20, 5, 26, 23, 12, 33, 17, 9, 24, 28, 3};

int main(void) {
  int best[CAP + 1];
  for (int c = 0; c <= CAP; c++) best[c] = 0;
  for (int i = 0; i < N; i++)
    for (int c = CAP; c >= weight[i]; c--) {
      int cand = best[c - weight[i]] + value[i];
      if (cand > best[c]) best[c] = cand;
    }

  /* reconstruct the chosen set with the same DP walk */
  int chosen[N];
  int c = CAP;
  for (int i = 0; i < N; i++) chosen[i] = 0;
  int dp2[N + 1][CAP + 1];
  for (int cc = 0; cc <= CAP; cc++) dp2[N][cc] = 0;
  for (int i = N - 1; i >= 0; i--)
    for (int cc = 0; cc <= CAP; cc++) {
      dp2[i][cc] = dp2[i + 1][cc];
      if (cc >= weight[i] && dp2[i + 1][cc - weight[i]] + value[i] > dp2[i][cc])
        dp2[i][cc] = dp2[i + 1][cc - weight[i]] + value[i];
    }
  for (int i = 0; i < N; i++)
    if (c >= weight[i] && dp2[i + 1][c - weight[i]] + value[i] == dp2[i][c]) {
      chosen[i] = 1;
      c -= weight[i];
    }

  int total_w = 0, total_v = 0;
  for (int i = 0; i < N; i++)
    if (chosen[i]) {
      total_w += weight[i];
      total_v += value[i];
    }

  /* brute force check */
  int bf_best = 0;
  for (unsigned int mask = 0; mask < (1u << N); mask++) {
    int w = 0, v = 0;
    for (int i = 0; i < N; i++)
      if (mask & (1u << i)) {
        w += weight[i];
        v += value[i];
      }
    if (w <= CAP && v > bf_best) bf_best = v;
  }

  printf("opt=%d brute=%d weight=%d value=%d\n", best[CAP], bf_best, total_w, total_v);
  printf("items:");
  for (int i = 0; i < N; i++)
    if (chosen[i]) printf(" %d", i);
  putchar('\n');
  printf("dp_ok=%d recon_ok=%d\n", best[CAP] == bf_best, total_v == best[CAP] && total_w <= CAP);
  return best[CAP] == bf_best && total_v == best[CAP] ? 0 : 1;
}
