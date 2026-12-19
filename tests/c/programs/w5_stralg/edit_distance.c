// FEATURES: lang.prog.text lang.expr.arith lang.expr.relational lang.expr.logical
// FEATURES: lang.stmt.for lang.stmt.if lang.stmt.while lang.expr.subscript
// FEATURES: lang.expr.conditional lang.decl.array-declarator lang.expr.compound-assign
// EXIT: 0
// ORACLE: any
/* Levenshtein edit distance: full DP tables for several word pairs, an
 * operation traceback with aligned strings for the first pair, and a
 * memoized recursive computation as a cross-check. */
#include <stdio.h>
#include <string.h>

#define MAXL 16

static const char *PAIRS[][2] = {
    {"kitten", "sitting"}, {"flaw", "lawn"}, {"edcba", "abcde"},
    {"same", "same"}, {"", "empty"}, {"abcdef", "azced"},
    {"dynamic", "programs"},
};
#define NPAIRS ((int)(sizeof PAIRS / sizeof PAIRS[0]))

static int d[MAXL + 1][MAXL + 1];
static int memo[MAXL + 1][MAXL + 1];

static int min3(int a, int b, int c) {
  int m = a < b ? a : b;
  return m < c ? m : c;
}

static int dist(const char *a, int na, const char *b, int nb) {
  int i, j;
  for (i = 0; i <= na; i++) d[i][0] = i;
  for (j = 0; j <= nb; j++) d[0][j] = j;
  for (i = 1; i <= na; i++)
    for (j = 1; j <= nb; j++) {
      int sub = d[i - 1][j - 1] + (a[i - 1] != b[j - 1]);
      d[i][j] = min3(d[i - 1][j] + 1, d[i][j - 1] + 1, sub);
    }
  return d[na][nb];
}

static int rec(const char *a, int i, const char *b, int j) {
  if (i == 0) return j;
  if (j == 0) return i;
  if (memo[i][j] >= 0) return memo[i][j];
  if (a[i - 1] == b[j - 1])
    memo[i][j] = rec(a, i - 1, b, j - 1);
  else
    memo[i][j] = 1 + min3(rec(a, i - 1, b, j), rec(a, i, b, j - 1),
                          rec(a, i - 1, b, j - 1));
  return memo[i][j];
}

int main(void) {
  int p, i, j, ok = 1;
  for (p = 0; p < NPAIRS; p++) {
    const char *a = PAIRS[p][0], *b = PAIRS[p][1];
    int na = (int)strlen(a), nb = (int)strlen(b), dd;
    for (i = 0; i <= na; i++)
      for (j = 0; j <= nb; j++) memo[i][j] = -1;
    dd = dist(a, na, b, nb);
    if (rec(a, na, b, nb) != dd) ok = 0;
    printf("%s -> %s dist=%d rec=%d\n", a, b, dd, rec(a, na, b, nb));
  }

  /* traceback for the first pair */
  {
    const char *a = PAIRS[0][0], *b = PAIRS[0][1];
    int na = (int)strlen(a), nb = (int)strlen(b);
    int dd = dist(a, na, b, nb);
    long long sum = 0;
    char ops[2 * MAXL + 1], aa[2 * MAXL + 1], bb[2 * MAXL + 1];
    int k = 0, ka = 0, kb = 0, cost = 0, x = 0, y = 0;
    for (i = 0; i <= na; i++)
      for (j = 0; j <= nb; j++) sum += d[i][j];
    i = na;
    j = nb;
    while (i > 0 || j > 0) {
      if (i > 0 && j > 0 && d[i][j] == d[i - 1][j - 1] + (a[i - 1] != b[j - 1])) {
        if (a[i - 1] == b[j - 1]) {
          ops[k++] = 'M';
        } else {
          ops[k++] = 'S';
          cost++;
        }
        aa[ka++] = a[i - 1];
        bb[kb++] = b[j - 1];
        i--;
        j--;
      } else if (i > 0 && d[i][j] == d[i - 1][j] + 1) {
        ops[k++] = 'D';
        aa[ka++] = a[i - 1];
        bb[kb++] = '-';
        cost++;
        i--;
      } else {
        ops[k++] = 'I';
        aa[ka++] = '-';
        bb[kb++] = b[j - 1];
        cost++;
        j--;
      }
    }
    ops[k] = '\0';
    aa[ka] = '\0';
    bb[kb] = '\0';
    /* reverse the three buffers */
    for (x = 0; x < k / 2; x++) {
      char t = ops[x];
      ops[x] = ops[k - 1 - x];
      ops[k - 1 - x] = t;
    }
    for (x = 0; x < ka / 2; x++) {
      char t = aa[x];
      aa[x] = aa[ka - 1 - x];
      aa[ka - 1 - x] = t;
    }
    for (x = 0; x < ka / 2; x++) {
      char t = bb[x];
      bb[x] = bb[ka - 1 - x];
      bb[ka - 1 - x] = t;
    }
    /* replay the script: it must transform a into b at the same cost */
    x = 0;
    y = 0;
    for (i = 0; i < k; i++) {
      if (ops[i] == 'M' || ops[i] == 'S') {
        if (ops[i] == 'M' && a[x] != b[y]) ok = 0;
        x++;
        y++;
      } else if (ops[i] == 'D') {
        x++;
      } else {
        y++;
      }
    }
    if (x != na || y != nb || cost != dd) ok = 0;
    printf("table_sum=%lld\n", sum);
    printf("ops=%s\n", ops);
    printf("top=%s\nbot=%s\n", aa, bb);
    printf("script_cost=%d\n", cost);
  }
  printf("verify=%d\n", ok);
  return ok ? 0 : 1;
}
