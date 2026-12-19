// FEATURES: lang.prog.data-structures lang.expr.arith lang.expr.logical
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.if lang.expr.subscript
// FEATURES: lang.decl.struct lang.decl.array-declarator lang.expr.member lang.expr.compound-assign
// EXIT: 0
// ORACLE: any
/* Aho-Corasick over a goto table built by BFS from a keyword trie, run over
 * a fixed demo text plus generated filler: per-pattern match counts, first
 * positions, and a cross-check against naive scanning. Edge value 0 means
 * "no edge"; node 0 is the root. */
#include <stdio.h>
#include <string.h>

#define MAXN 64 /* goto-table nodes */
#define K 26

static int g[MAXN][K]; /* goto table, 0 = absent */
static int fail[MAXN];
static int pat_end[MAXN]; /* pattern index terminating at node, else -1 */
static int nodes = 1;     /* node 0 is the root */

static const char *PATS[] = {"he", "she", "his", "hers"};
#define NP ((int)(sizeof PATS / sizeof PATS[0]))

static unsigned int nextr(void) {
  static unsigned long long st = 0x9E3779B97F4A7C15ULL;
  st = st * 6364136223846793005ULL + 1442695040888963407ULL;
  return (unsigned int)(st >> 33);
}

static int add_node(void) {
  int c;
  for (c = 0; c < K; c++) g[nodes][c] = 0;
  pat_end[nodes] = -1;
  return nodes++;
}

static void insert(const char *w, int idx) {
  int v = 0, i;
  for (i = 0; w[i]; i++) {
    int c = w[i] - 'a';
    if (!g[v][c]) g[v][c] = add_node();
    v = g[v][c];
  }
  pat_end[v] = idx;
}

int main(void) {
  int i, c, ok = 1;
  for (i = 0; i < NP; i++) insert(PATS[i], i);
  printf("nodes=%d\n", nodes);
  if (nodes >= MAXN) return 1;

  /* BFS build of failure links; depth-1 nodes fail to the root */
  {
    int queue[MAXN], qh = 0, qt = 0;
    for (c = 0; c < K; c++) {
      int v = g[0][c];
      if (v) {
        fail[v] = 0;
        queue[qt++] = v;
      }
    }
    while (qh < qt) {
      int v = queue[qh++];
      for (c = 0; c < K; c++) {
        int u = g[v][c];
        if (u) {
          int f = fail[v];
          while (f && !g[f][c]) f = fail[f];
          fail[u] = g[f][c] == u ? 0 : g[f][c];
          queue[qt++] = u;
        }
      }
    }
  }
  printf("fail:");
  for (i = 1; i < nodes; i++) printf(" %d", fail[i]);
  printf("\n");

  {
    const char *base = "ushersheishishershe";
    char text[512];
    int n = 0, j;
    for (i = 0; base[i]; i++) text[n++] = base[i];
    for (j = 0; j < 60; j++) {
      text[n++] = (char)('a' + (int)(nextr() % 5u));
      if (j % 7 == 3) text[n++] = 's';
      if (j % 11 == 5) text[n++] = 'h';
      if (j % 13 == 6) text[n++] = 'e';
    }
    text[n] = '\0';
    printf("text=%s\n", text);

    {
      int count[8], first[8];
      int state = 0, p;
      for (p = 0; p < NP; p++) {
        count[p] = 0;
        first[p] = -1;
      }
      for (i = 0; i < n; i++) {
        c = text[i] - 'a';
        while (state && !g[state][c]) state = fail[state];
        state = g[state][c] ? g[state][c] : 0;
        for (j = state; j > 0; j = fail[j])
          if (pat_end[j] >= 0) {
            int pi = pat_end[j];
            count[pi]++;
            if (first[pi] < 0) first[pi] = i - (int)strlen(PATS[pi]) + 1;
          }
      }
      for (p = 0; p < NP; p++)
        printf("%-6s count=%d first=%d\n", PATS[p], count[p], first[p]);

      /* naive cross-check */
      for (p = 0; p < NP; p++) {
        int m = (int)strlen(PATS[p]), cnt = 0, fpos = -1;
        for (i = 0; i + m <= n; i++) {
          int match = 1;
          for (j = 0; j < m; j++)
            if (text[i + j] != PATS[p][j]) {
              match = 0;
              break;
            }
          if (match) {
            cnt++;
            if (fpos < 0) fpos = i;
          }
        }
        if (cnt != count[p] || fpos != first[p]) ok = 0;
      }
    }
  }
  printf("verify=%d\n", ok);
  return ok ? 0 : 1;
}
