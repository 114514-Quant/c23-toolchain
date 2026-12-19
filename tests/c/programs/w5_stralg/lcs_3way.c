// FEATURES: lang.prog.text lang.expr.arith lang.expr.relational lang.expr.logical
// FEATURES: lang.stmt.for lang.stmt.if lang.stmt.while lang.expr.subscript
// FEATURES: lang.decl.array-declarator lang.decl.pointer-declarator lang.expr.compound-assign
// EXIT: 0
// ORACLE: any
/* Longest common subsequence of three strings: a 3-D DP table, pairwise 2-D
 * LCS with reconstruction, and verification that the 3-way answer really is
 * a common subsequence of all three inputs. */
#include <stdio.h>
#include <string.h>

#define NA 12
#define NB 11
#define NC 10

static const char *A = "abcabdcabcde";
static const char *B = "bcabdabcabe";
static const char *C = "cabdcabcda";

static int d3[NA + 1][NB + 1][NC + 1];
static int d2[NA + 1][NB + 1];

static int imax(int a, int b) { return a >= b ? a : b; }

/* pairwise LCS with reconstruction into out (NUL-terminated); returns length */
static int lcs2(const char *x, int nx, const char *y, int ny, char *out) {
  int i, j, k;
  for (i = 0; i <= nx; i++) d2[i][0] = 0;
  for (j = 0; j <= ny; j++) d2[0][j] = 0;
  for (i = 1; i <= nx; i++)
    for (j = 1; j <= ny; j++) {
      if (x[i - 1] == y[j - 1])
        d2[i][j] = d2[i - 1][j - 1] + 1;
      else
        d2[i][j] = imax(d2[i - 1][j], d2[i][j - 1]);
    }
  k = d2[nx][ny];
  out[k] = '\0';
  i = nx;
  j = ny;
  while (i > 0 && j > 0) {
    if (x[i - 1] == y[j - 1]) {
      out[k - 1] = x[i - 1];
      k--;
      i--;
      j--;
    } else if (d2[i - 1][j] >= d2[i][j - 1]) {
      i--;
    } else {
      j--;
    }
  }
  return d2[nx][ny];
}

/* is sub a subsequence of s? */
static int is_subseq(const char *sub, const char *s) {
  while (*s) {
    if (*sub == *s) sub++;
    if (!*sub) return 1;
    s++;
  }
  return *sub == '\0';
}

int main(void) {
  int i, j, k, ok = 1;
  long long sum = 0;
  char ab[NB + 1], ac[NC + 1], bc[NC + 1], lcs3[NA + 1];

  for (i = 0; i <= NA; i++)
    for (j = 0; j <= NB; j++)
      for (k = 0; k <= NC; k++) d3[i][j][k] = 0;

  for (i = 1; i <= NA; i++)
    for (j = 1; j <= NB; j++)
      for (k = 1; k <= NC; k++) {
        if (A[i - 1] == B[j - 1] && B[j - 1] == C[k - 1])
          d3[i][j][k] = d3[i - 1][j - 1][k - 1] + 1;
        else
          d3[i][j][k] = imax(imax(d3[i - 1][j][k], d3[i][j - 1][k]), d3[i][j][k - 1]);
      }

  for (i = 0; i <= NA; i++)
    for (j = 0; j <= NB; j++)
      for (k = 0; k <= NC; k++) sum += d3[i][j][k];

  printf("lcs3=%d table_sum=%lld\n", d3[NA][NB][NC], sum);

  lcs2(A, NA, B, NB, ab);
  lcs2(A, NA, C, NC, ac);
  lcs2(B, NB, C, NC, bc);
  printf("lcs2 ab=%d ac=%d bc=%d\n", (int)strlen(ab), (int)strlen(ac), (int)strlen(bc));
  printf("ab=%s\nac=%s\nbc=%s\n", ab, ac, bc);

  /* backtrack the 3-D table to recover one 3-way LCS */
  {
    int t = d3[NA][NB][NC];
    i = NA;
    j = NB;
    k = NC;
    lcs3[t] = '\0';
    while (i > 0 && j > 0 && k > 0) {
      if (A[i - 1] == B[j - 1] && B[j - 1] == C[k - 1] &&
          d3[i][j][k] == d3[i - 1][j - 1][k - 1] + 1) {
        lcs3[t - 1] = A[i - 1];
        t--;
        i--;
        j--;
        k--;
      } else if (d3[i - 1][j][k] == d3[i][j][k]) {
        i--;
      } else if (d3[i][j - 1][k] == d3[i][j][k]) {
        j--;
      } else {
        k--;
      }
    }
  }
  printf("lcs3_str=%s\n", lcs3);
  if (!is_subseq(lcs3, A) || !is_subseq(lcs3, B) || !is_subseq(lcs3, C)) ok = 0;
  if ((int)strlen(lcs3) != d3[NA][NB][NC]) ok = 0;
  {
    int m = (int)strlen(ab);
    if (d3[NA][NB][NC] > m || d3[NA][NB][NC] > (int)strlen(ac) ||
        d3[NA][NB][NC] > (int)strlen(bc))
      ok = 0;
  }
  printf("subseq_ok=%d\n", ok);
  printf("verify=%d\n", ok);
  return ok ? 0 : 1;
}
