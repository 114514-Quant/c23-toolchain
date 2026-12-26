// FEATURES: lang.prog.text lang.expr.arith lang.expr.relational lang.expr.logical
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.if lang.decl.array-declarator
// FEATURES: lang.expr.subscript lang.expr.compound-assign lang.decl.struct lang.expr.member
// EXIT: 0
// ORACLE: any
/* KMP string matching: failure tables, all occurrences of eight patterns in
 * a generated text, cross-checked against a naive matcher.  Both algorithms
 * count character comparisons; the report shows the work each one does. */
#include <stdio.h>
#include <string.h>

#define MAXP 17
#define TEXTN 200
#define MAXM 64

typedef struct {
  char pat[MAXP];
  int len;
  int fail[MAXP];
} Kmp;

typedef struct {
  int pos[MAXM];
  int count;
} Matches;

static const char *PATTERNS[] = {
    "abab", "aab", "cabc", "bcb", "ababa", "cc", "bac", "ababca",
};
#define NPAT ((int)(sizeof PATTERNS / sizeof PATTERNS[0]))

static unsigned int nextr(void) {
  static unsigned long long st = 0x9E3779B97F4A7C15ULL;
  st = st * 6364136223846793005ULL + 1442695040888963407ULL;
  return (unsigned int)(st >> 33);
}

static void build_failure(Kmp *k) {
  int j = 0;
  k->fail[0] = 0;
  for (int i = 1; i < k->len; i++) {
    while (j > 0 && k->pat[i] != k->pat[j]) j = k->fail[j - 1];
    if (k->pat[i] == k->pat[j]) j++;
    k->fail[i] = j;
  }
}

static int kmp_find(const char *text, int tn, const Kmp *k, Matches *m, long long *cmp) {
  int j = 0;
  m->count = 0;
  *cmp = 0;
  for (int i = 0; i < tn; i++) {
    char c = text[i];
    while (j > 0) {
      (*cmp)++;
      if (c == k->pat[j]) break;
      j = k->fail[j - 1];
    }
    if (j == 0) {
      (*cmp)++;
      if (c == k->pat[0]) j = 1;
    } else {
      j++;
    }
    if (j == k->len) {
      if (m->count < MAXM) m->pos[m->count] = i + 1 - k->len;
      m->count++;
      j = k->fail[j - 1];
    }
  }
  return m->count;
}

static int naive_find(const char *text, int tn, const char *p, int pn, int *count, long long *cmp) {
  *count = 0;
  *cmp = 0;
  for (int i = 0; i + pn <= tn; i++) {
    int j = 0;
    while (j < pn) {
      (*cmp)++;
      if (text[i + j] != p[j]) break;
      j++;
    }
    if (j == (pn)) (*count)++;
  }
  return *count;
}

int main(void) {
  char text[TEXTN + 1];
  int i, p;
  for (i = 0; i < TEXTN; i++) text[i] = (char)('a' + (int)(nextr() % 3u));
  text[TEXTN] = '\0';
  for (p = 0; p < NPAT; p++) {
    int off = (p * 23 + 5) % (TEXTN - 16);
    int plen = (int)strlen(PATTERNS[p]);
    for (i = 0; i < plen; i++) text[off + i] = PATTERNS[p][i];
  }
  printf("text_len=%d\n", TEXTN);

  long long tot_kmp = 0, tot_naive = 0;
  int ok = 1;
  for (p = 0; p < NPAT; p++) {
    Kmp k;
    Matches m;
    int ncount, lim;
    long long c1, c2;
    k.len = (int)strlen(PATTERNS[p]);
    strcpy(k.pat, PATTERNS[p]);
    build_failure(&k);
    kmp_find(text, TEXTN, &k, &m, &c1);
    naive_find(text, TEXTN, k.pat, k.len, &ncount, &c2);
    printf("pat=%-7s fail=[", k.pat);
    for (i = 0; i < k.len; i++) printf("%s%d", i ? "," : "", k.fail[i]);
    printf("] hits=%d naive=%d\n", m.count, ncount);
    printf("  cmp kmp=%lld naive=%lld pos=", c1, c2);
    if (m.count == 0) {
      printf("-");
    } else {
      lim = m.count < 6 ? m.count : 6;
      for (i = 0; i < lim; i++) printf("%s%d", i ? "," : "", m.pos[i]);
    }
    printf("\n");
    if (m.count != ncount) ok = 0;
    for (i = 0; i < m.count && i < MAXM; i++) {
      int q;
      if (m.pos[i] < 0 || m.pos[i] + k.len > TEXTN) ok = 0;
      for (q = 0; q < k.len; q++)
        if (text[m.pos[i] + q] != k.pat[q]) ok = 0;
    }
    tot_kmp += c1;
    tot_naive += c2;
  }
  printf("total_cmp kmp=%lld naive=%lld\n", tot_kmp, tot_naive);
  printf("verify=%d\n", ok);
  return ok ? 0 : 1;
}
