// FEATURES: lang.prog.data-structures lang.expr.arith lang.expr.relational lang.expr.logical
// FEATURES: lang.stmt.for lang.stmt.if lang.stmt.while lang.expr.subscript
// FEATURES: lang.decl.struct lang.decl.array-declarator lang.expr.member lang.expr.compound-assign
// EXIT: 0
// ORACLE: any
/* A 26-way trie over lowercase words: insertion into a node pool, subtree
 * word counts for prefix queries, a sorted DFS listing, membership checks
 * and the longest common prefix of a word set. */
#include <stdio.h>
#include <string.h>

#define POOL 256

typedef struct {
  int child[26];
  int is_word;
  int words; /* number of words in this subtree */
} Node;

static Node pool[POOL];
static int used = 1; /* pool[0] is the root */

static const char *WORDS[] = {
    "cat", "car", "cart", "care", "dog", "do", "door", "dorm",
    "a", "an", "ant", "ante", "antelope", "zoo", "zone", "zinc",
};
#define NWORDS ((int)(sizeof WORDS / sizeof WORDS[0]))

static int insert(const char *w) {
  int v = 0, i;
  for (i = 0; w[i]; i++) {
    int c = w[i] - 'a';
    if (c < 0 || c >= 26) return 0;
    if (!pool[v].child[c]) {
      if (used >= POOL) return 0;
      pool[v].child[c] = used++;
    }
    v = pool[v].child[c];
  }
  pool[v].is_word = 1;
  return 1;
}

static int walk(const char *w) {
  int v = 0, i;
  for (i = 0; w[i]; i++) {
    int c = w[i] - 'a';
    if (c < 0 || c >= 26) return 0;
    v = pool[v].child[c];
    if (!v) return 0;
  }
  return pool[v].is_word;
}

static int count_words(int v) {
  int c, total = pool[v].is_word;
  for (c = 0; c < 26; c++)
    if (pool[v].child[c]) total += count_words(pool[v].child[c]);
  pool[v].words = total;
  return total;
}

static int node_of_prefix(const char *p) {
  int v = 0, i;
  for (i = 0; p[i]; i++) {
    int c = p[i] - 'a';
    v = pool[v].child[c];
    if (!v) return -1;
  }
  return v;
}

static int pool_count(const char *p) {
  int v = node_of_prefix(p);
  return v > 0 ? pool[v].words : 0;
}

static char out[POOL];
static int outn;

static void dfs(int v, int depth) {
  int c;
  if (pool[v].is_word) {
    out[depth] = '\0';
    printf("%s ", out);
  }
  for (c = 0; c < 26; c++) {
    if (pool[v].child[c]) {
      out[depth] = (char)('a' + c);
      dfs(pool[v].child[c], depth + 1);
    }
  }
}

static void list_prefix(const char *p) {
  int v = node_of_prefix(p), i;
  outn = 0;
  for (i = 0; p[i]; i++) out[outn++] = p[i];
  if (v > 0) dfs(v, outn);
  printf("\n");
}

int main(void) {
  int i, ok = 1;
  for (i = 0; i < NWORDS; i++)
    if (!insert(WORDS[i])) ok = 0;
  printf("words=%d nodes=%d\n", NWORDS, used);
  if (count_words(0) != NWORDS) ok = 0;

  printf("sorted:");
  outn = 0;
  dfs(0, 0);
  printf("\n");

  printf("prefix car=%d do=%d ant=%d z=%d x=%d\n", pool_count("car"),
         pool_count("do"), pool_count("ant"), pool_count("z"), pool_count("x"));
  printf("with_do:");
  list_prefix("do");

  printf("member:");
  for (i = 0; i < NWORDS; i++) printf(" %s=%d", WORDS[i], walk(WORDS[i]));
  printf("\n");
  {
    const char *neg[] = {"ca", "cars", "zoos", "d", "antelopes", "doormat"};
    printf("absent:");
    for (i = 0; i < 6; i++) printf(" %s=%d", neg[i], walk(neg[i]));
    printf("\n");
  }

  /* longest common prefix of all words, via the trie and by direct compare */
  {
    int v = 0, depth = 0;
    while (!pool[v].is_word && pool[v].words == NWORDS) {
      int c, kids = 0, next = 0;
      for (c = 0; c < 26; c++)
        if (pool[v].child[c]) {
          kids++;
          next = pool[v].child[c];
        }
      if (kids != 1) break;
      v = next;
      depth++;
    }
    {
      int lcp = (int)strlen(WORDS[0]);
      for (i = 1; i < NWORDS; i++) {
        int j = 0;
        while (WORDS[i][j] && WORDS[0][j] && WORDS[i][j] == WORDS[0][j]) j++;
        if (j < lcp) lcp = j;
      }
      printf("lcp_all=%d direct=%d\n", depth, lcp);
      if (depth != lcp) ok = 0;
    }
  }
  printf("verify=%d\n", ok);
  return ok ? 0 : 1;
}
