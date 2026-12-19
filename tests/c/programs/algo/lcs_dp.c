// FEATURES: lang.prog.numeric lang.expr.arith lang.expr.relational lang.expr.logical
// FEATURES: lang.stmt.for lang.stmt.if lang.decl.array-declarator lang.expr.subscript
// FEATURES: lang.expr.conditional lang.expr.string-literal-obj lang.expr.member
// EXIT: 0
// ORACLE: any
/* Longest common subsequence: O(len_a * len_b) dynamic programming with
 * traceback, plus a checksum over the whole DP table.  The LCS length is
 * additionally verified against a recursive memoized computation. */
#include <stdio.h>
#include <string.h>

#define MAXA 24
#define MAXB 20

static const char *A = "ABCBDABABDBACBDCABCBDA";
static const char *B = "BDCABADCBADCABDCA";

static int dp[MAXA + 1][MAXB + 1];
static int memo[MAXA + 1][MAXB + 1];

static int lcs_memo(int i, int j) {
  if (i == 0 || j == 0) return 0;
  if (memo[i][j] != -1) return memo[i][j];
  if (A[i - 1] == B[j - 1]) memo[i][j] = 1 + lcs_memo(i - 1, j - 1);
  else memo[i][j] = lcs_memo(i - 1, j) > lcs_memo(i, j - 1) ? lcs_memo(i - 1, j) : lcs_memo(i, j - 1);
  return memo[i][j];
}

int main(void) {
  int la = (int)strlen(A), lb = (int)strlen(B);
  for (int i = 0; i <= la; i++) dp[i][0] = 0;
  for (int j = 0; j <= lb; j++) dp[0][j] = 0;
  for (int i = 1; i <= la; i++)
    for (int j = 1; j <= lb; j++) {
      if (A[i - 1] == B[j - 1]) dp[i][j] = dp[i - 1][j - 1] + 1;
      else if (dp[i - 1][j] >= dp[i][j - 1]) dp[i][j] = dp[i - 1][j];
      else dp[i][j] = dp[i][j - 1];
    }
  for (int i = 0; i <= la; i++)
    for (int j = 0; j <= lb; j++) memo[i][j] = -1;

  long long table_sum = 0;
  for (int i = 0; i <= la; i++)
    for (int j = 0; j <= lb; j++) table_sum += dp[i][j];

  /* traceback from (la, lb) */
  char lcs[MAXA + 1];
  int k = 0;
  int i = la, j = lb;
  while (i > 0 && j > 0) {
    if (A[i - 1] == B[j - 1]) {
      lcs[k++] = A[i - 1];
      i--;
      j--;
    } else if (dp[i - 1][j] >= dp[i][j - 1]) {
      i--;
    } else {
      j--;
    }
  }
  lcs[k] = 0;
  /* reversed */
  for (int x = 0; x < k / 2; x++) {
    char t = lcs[x];
    lcs[x] = lcs[k - 1 - x];
    lcs[k - 1 - x] = t;
  }

  int len_dp = dp[la][lb];
  int len_memo = lcs_memo(la, lb);
  printf("len=%d memo_len=%d table_sum=%lld\n", len_dp, len_memo, table_sum);
  printf("lcs=%s\n", lcs);
  /* the LCS itself must be a common subsequence: greedy check */
  int ok = len_dp == len_memo && (int)strlen(lcs) == len_dp;
  int pa = 0, pb = 0;
  for (int x = 0; x < k; x++) {
    while (pa < la && A[pa] != lcs[x]) pa++;
    while (pb < lb && B[pb] != lcs[x]) pb++;
    if (pa == la || pb == lb) ok = 0;
    pa++;
    pb++;
  }
  printf("subseq_ok=%d\n", ok);
  return ok ? 0 : 1;
}
