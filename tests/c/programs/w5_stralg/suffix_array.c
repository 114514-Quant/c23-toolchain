// FEATURES: lang.prog.sort lang.expr.arith lang.expr.shift lang.expr.bitwise
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.if lang.expr.subscript
// FEATURES: lang.decl.array-declarator lang.decl.array-param-static lang.expr.compound-assign
// EXIT: 0
// ORACLE: any
/* Suffix array of a generated string built by prefix doubling with a merge
 * sort, LCP array by Kasai's algorithm, and the longest repeated substring.
 * The order is verified against direct suffix comparisons. */
#include <stdio.h>
#include <string.h>

#define N 32

static char s[N + 1];
static int sa[N], rnk[N], tmp[N], lcp[N];

static unsigned int nextr(void) {
  static unsigned long long st = 0x2545F4914F6CDD1DULL;
  st = st * 6364136223846793005ULL + 1442695040888963407ULL;
  return (unsigned int)(st >> 33);
}

/* stable bottom-up merge sort of sa[] by the pair (rnk[i], rnk[i + k]) */
static void sort_sa(int n, int k, const int *rnk, int *sa) {
  int buf[N], width, lo;
  for (width = 1; width < n; width *= 2) {
    for (lo = 0; lo < n; lo += 2 * width) {
      int mid = lo + width < n ? lo + width : n;
      int hi = lo + 2 * width < n ? lo + 2 * width : n;
      int i = lo, j = mid, t = lo;
      while (i < mid && j < hi) {
        int a = sa[i], b = sa[j];
        int ra = a + k < n ? rnk[a + k] : -1;
        int rb = b + k < n ? rnk[b + k] : -1;
        if (rnk[a] < rnk[b] || (rnk[a] == rnk[b] && ra < rb))
          buf[t++] = sa[i++];
        else
          buf[t++] = sa[j++];
      }
      while (i < mid) buf[t++] = sa[i++];
      while (j < hi) buf[t++] = sa[j++];
      for (i = lo; i < hi; i++) sa[i] = buf[i];
    }
  }
}

/* brute-force LCP of two suffix positions */
static int blcp(int i, int j) {
  int k = 0;
  while (i + k < N && j + k < N && s[i + k] == s[j + k]) k++;
  return k;
}

int main(void) {
  int n = N, i, k, ok = 1;
  for (i = 0; i < n; i++) s[i] = (char)('a' + (int)(nextr() % 4u));
  s[n] = '\0';
  printf("s=%s\n", s);

  for (i = 0; i < n; i++) {
    sa[i] = i;
    rnk[i] = (int)(unsigned char)s[i];
  }
  for (k = 1;; k *= 2) {
    sort_sa(n, k, rnk, sa);
    tmp[sa[0]] = 0;
    for (i = 1; i < n; i++) {
      int a = sa[i - 1], b = sa[i];
      int same = rnk[a] == rnk[b];
      if (same) {
        int ra = a + k < n ? rnk[a + k] : -1;
        int rb = b + k < n ? rnk[b + k] : -1;
        same = ra == rb;
      }
      tmp[b] = tmp[a] + (same ? 0 : 1);
    }
    for (i = 0; i < n; i++) rnk[i] = tmp[i];
    if (rnk[sa[n - 1]] == n - 1 || k >= n) break;
  }

  /* Kasai: lcp[r] = LCP(sa[r], sa[r+1]) */
  {
    int h = 0;
    for (i = 0; i < n; i++) {
      if (rnk[i] == n - 1) {
        h = 0;
        lcp[n - 1] = 0;
        continue;
      }
      {
        int j = sa[rnk[i] + 1];
        while (i + h < n && j + h < n && s[i + h] == s[j + h]) h++;
        lcp[rnk[i]] = h;
        if (h > 0) h--;
      }
    }
  }

  printf("sa:");
  for (i = 0; i < n; i++) printf(" %d", sa[i]);
  printf("\n");
  printf("lcp:");
  for (i = 0; i < n; i++) printf(" %d", lcp[i]);
  printf("\n");

  {
    int best = 0, at = -1;
    long long sum = 0;
    for (i = 0; i < n; i++) {
      sum += lcp[i];
      if (lcp[i] > best) {
        best = lcp[i];
        at = sa[i];
      }
    }
    printf("max_lcp=%d at=%d sum=%lld\n", best, at, sum);
    if (best > 0) {
      char buf[N + 1];
      for (i = 0; i < best; i++) buf[i] = s[at + i];
      buf[best] = '\0';
      printf("lrs=%s\n", buf);
    } else {
      printf("lrs=-\n");
    }
  }

  /* verify: sa is a permutation and suffix order matches strcmp */
  {
    int seen[N];
    for (i = 0; i < n; i++) seen[i] = 0;
    for (i = 0; i < n; i++) {
      if (sa[i] < 0 || sa[i] >= n || seen[sa[i]]) ok = 0;
      if (sa[i] >= 0 && sa[i] < n) seen[sa[i]] = 1;
    }
    for (i = 0; i + 1 < n; i++) {
      char a[N + 1], b[N + 1];
      strcpy(a, s + sa[i]);
      strcpy(b, s + sa[i + 1]);
      if (strcmp(a, b) > 0) ok = 0;
      if (blcp(sa[i], sa[i + 1]) != lcp[i]) ok = 0;
    }
  }
  printf("verify=%d\n", ok);
  return ok ? 0 : 1;
}
