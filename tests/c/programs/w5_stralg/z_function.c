// FEATURES: lang.prog.text lang.expr.arith lang.expr.relational lang.expr.logical
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.if lang.expr.subscript
// FEATURES: lang.expr.compound-assign lang.decl.array-declarator lang.expr.equality
// EXIT: 0
// ORACLE: any
/* Z-function (prefix lengths): the Z array of a fixed string, pattern search
 * through a separator concatenation, smallest-period detection, and a
 * brute-force cross-check of every value. */
#include <stdio.h>
#include <string.h>

#define N 48

static int z[N];

static void z_array(const char *s, int n, int *z) {
  int l = 0, r = 0, i;
  z[0] = n;
  for (i = 1; i < n; i++) {
    int k = 0;
    if (i < r) {
      k = z[i - l];
      if (k > r - i) k = r - i;
    }
    while (i + k < n && s[k] == s[i + k]) k++;
    z[i] = k;
    if (i + k > r) {
      l = i;
      r = i + k;
    }
  }
}

static int brute_lcp(const char *s, int n, int i) {
  int k = 0;
  while (i + k < n && s[k] == s[i + k]) k++;
  return k;
}

int main(void) {
  const char *s = "aabxaabxcaabxaabxay";
  int n = (int)strlen(s);
  int i, ok = 1;
  z_array(s, n, z);
  printf("s=%s n=%d\n", s, n);
  printf("z:");
  for (i = 0; i < n; i++) printf(" %d", z[i]);
  printf("\n");
  for (i = 1; i < n; i++) {
    int b = brute_lcp(s, n, i);
    if (b != z[i]) ok = 0;
  }
  printf("brute_check=%d\n", ok);

  {
    char t[2 * N];
    const char *pat = "aabx";
    int m = (int)strlen(pat), tn = 0, hits = 0;
    for (i = 0; i < m; i++) t[tn++] = pat[i];
    t[tn++] = '\1';
    for (i = 0; i < n; i++) t[tn++] = s[i];
    z_array(t, tn, z);
    printf("search pat=%s m=%d hits:", pat, m);
    for (i = m + 1; i < tn; i++) {
      if (z[i] >= m) {
        printf(" %d", i - m - 1);
        hits++;
      }
    }
    if (!hits) printf(" none");
    printf("\n");
    {
      int i2, j2, cnt = 0;
      for (i2 = 0; s[i2]; i2++) {
        for (j2 = 0; pat[j2] && s[i2 + j2] == pat[j2]; j2++)
          ;
        if (!pat[j2]) cnt++;
      }
      if (cnt != hits) ok = 0;
      printf("naive_hits=%d\n", cnt);
    }
  }

  {
    const char *w[4];
    int wl[4], q;
    w[0] = "abcabcabcab";
    wl[0] = 11;
    w[1] = "aaaaa";
    wl[1] = 5;
    w[2] = "abab";
    wl[2] = 4;
    w[3] = "abcdef";
    wl[3] = 6;
    for (q = 0; q < 4; q++) {
      int j, n2 = wl[q], per = 0;
      z_array(w[q], n2, z);
      for (j = 1; j < n2; j++) {
        if (j + z[j] == n2) {
          per = j;
          break;
        }
      }
      printf("w=%-12s n=%d period=%d\n", w[q], n2, per);
    }
  }
  printf("verify=%d\n", ok);
  return ok ? 0 : 1;
}
