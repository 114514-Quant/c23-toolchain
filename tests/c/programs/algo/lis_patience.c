// FEATURES: lang.prog.sort lang.expr.arith lang.expr.relational lang.expr.logical
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.if lang.decl.array-declarator
// FEATURES: lang.expr.subscript lang.expr.compound-assign lang.expr.incdec
// EXIT: 0
// ORACLE: any
/* Longest (strictly) increasing subsequence: O(n log n) patience algorithm
 * with reconstruction, cross-checked against the O(n^2) DP. */
#include <stdio.h>

#define N 30

static int seq[N] = {10, 22, 9, 33, 21, 50, 41, 60, 80, 3,
                     15, 27, 42, 66, 98, 1, 5, 44, 71, 7,
                     34, 88, 13, 55, 76, 90, 26, 48, 62, 99};

static int tails[N], tail_idx[N], prev_idx[N];

static int lower_bound_pos(const int *v, int n, int x) {
  int lo = 0, hi = n;
  while (lo < hi) {
    int mid = lo + (hi - lo) / 2;
    if (v[mid] < x) lo = mid + 1;
    else hi = mid;
  }
  return lo;
}

int main(void) {
  int len = 0;
  for (int i = 0; i < N; i++) prev_idx[i] = -1;
  for (int i = 0; i < N; i++) {
    int pos = lower_bound_pos(tails, len, seq[i]);
    if (pos == len) len++;
    tails[pos] = seq[i];
    tail_idx[pos] = i;
    prev_idx[i] = pos > 0 ? tail_idx[pos - 1] : -1;
  }
  /* reconstruct */
  int out[N];
  int k = 0;
  for (int cur = tail_idx[len - 1]; cur != -1; cur = prev_idx[cur]) out[k++] = seq[cur];
  for (int x = 0; x < k / 2; x++) {
    int t = out[x];
    out[x] = out[k - 1 - x];
    out[k - 1 - x] = t;
  }

  /* O(n^2) DP cross-check */
  int dp[N];
  int best = 0;
  for (int i = 0; i < N; i++) {
    dp[i] = 1;
    for (int j = 0; j < i; j++)
      if (seq[j] < seq[i] && dp[j] + 1 > dp[i]) dp[i] = dp[j] + 1;
    if (dp[i] > best) best = dp[i];
  }

  int strictly_increasing = 1;
  for (int x = 1; x < k; x++)
    if (out[x - 1] >= out[x]) strictly_increasing = 0;

  printf("lis_len=%d dp_len=%d\n", len, best);
  printf("lis:");
  for (int x = 0; x < k; x++) printf(" %d", out[x]);
  putchar('\n');
  printf("increasing=%d agree=%d\n", strictly_increasing, len == best);
  return strictly_increasing && len == best ? 0 : 1;
}
