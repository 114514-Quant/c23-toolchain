// FEATURES: lang.prog.sort lang.expr.arith lang.expr.relational lang.expr.logical
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.if lang.decl.struct lang.decl.typedef
// FEATURES: lang.init.struct lang.expr.member lang.expr.subscript lang.func.recursion
// EXIT: 0
// ORACLE: any
/* Kruskal's minimum spanning tree: edges sorted by weight (stable insertion
 * sort), union-find with path compression and union by rank.  Prints the
 * chosen edges, total weight, and verifies the tree spans all nodes. */
#include <stdio.h>

#define N 10
#define E 18

typedef struct {
  int u, v, w, id;
} Edge;

static Edge edges[E] = {
    {0, 1, 4, 0}, {0, 7, 8, 1}, {1, 2, 8, 2}, {1, 7, 11, 3}, {2, 3, 7, 4},
    {2, 8, 2, 5}, {2, 5, 4, 6}, {3, 4, 9, 7}, {3, 5, 14, 8}, {4, 5, 10, 9},
    {5, 6, 2, 10}, {6, 7, 1, 11}, {6, 8, 6, 12}, {7, 8, 7, 13}, {0, 2, 12, 14},
    {3, 9, 3, 15}, {4, 9, 5, 16}, {8, 9, 13, 17}};

static int parent[N], rank_[N];

static int find(int x) {
  while (parent[x] != x) {
    parent[x] = parent[parent[x]];
    x = parent[x];
  }
  return x;
}

static void unite(int a, int b) {
  a = find(a);
  b = find(b);
  if (a == b) return;
  if (rank_[a] < rank_[b]) {
    int t = a;
    a = b;
    b = t;
  }
  parent[b] = a;
  if (rank_[a] == rank_[b]) rank_[a]++;
}

int main(void) {
  /* stable insertion sort by weight */
  for (int i = 1; i < E; i++) {
    Edge key = edges[i];
    int j = i - 1;
    while (j >= 0 && edges[j].w > key.w) {
      edges[j + 1] = edges[j];
      j--;
    }
    edges[j + 1] = key;
  }

  for (int i = 0; i < N; i++) {
    parent[i] = i;
    rank_[i] = 0;
  }

  int total = 0, used = 0;
  printf("mst:");
  for (int i = 0; i < E && used < N - 1; i++) {
    if (find(edges[i].u) != find(edges[i].v)) {
      unite(edges[i].u, edges[i].v);
      total += edges[i].w;
      used++;
      printf(" %d-%d(%d)", edges[i].u, edges[i].v, edges[i].w);
    }
  }
  putchar('\n');

  int root = find(0), spans = 1;
  for (int i = 1; i < N; i++)
    if (find(i) != root) spans = 0;

  printf("weight=%d edges=%d spans=%d\n", total, used, spans);
  return spans && used == N - 1 ? 0 : 1;
}
