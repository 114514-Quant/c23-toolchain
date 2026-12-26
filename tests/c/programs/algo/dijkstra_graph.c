// FEATURES: lang.prog.sort lang.expr.arith lang.expr.relational lang.expr.logical
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.if lang.decl.array-declarator
// FEATURES: lang.init.designated lang.expr.subscript lang.expr.conditional
// EXIT: 0
// ORACLE: any
/* Dijkstra's shortest paths on a fixed 9-node graph (adjacency matrix,
 * simple O(V^2) selection).  Prints all distances, the path to the farthest
 * node, and verifies each distance against Bellman-Ford. */
#include <stdio.h>

#define V 9
#define INF 1000000

static int graph[V][V] = {
    {0, 4, 0, 0, 0, 0, 0, 8, 0},
    {4, 0, 8, 0, 0, 0, 0, 11, 0},
    {0, 8, 0, 7, 0, 4, 0, 0, 2},
    {0, 0, 7, 0, 9, 14, 0, 0, 0},
    {0, 0, 0, 9, 0, 10, 0, 0, 0},
    {0, 0, 4, 14, 10, 0, 2, 0, 0},
    {0, 0, 0, 0, 0, 2, 0, 1, 6},
    {8, 11, 0, 0, 0, 0, 1, 0, 7},
    {0, 0, 2, 0, 0, 0, 6, 7, 0}};

int main(void) {
  int dist[V], prev[V], done[V];
  for (int i = 0; i < V; i++) {
    dist[i] = INF;
    prev[i] = -1;
    done[i] = 0;
  }
  dist[0] = 0;
  for (int round = 0; round < V; round++) {
    int u = -1;
    for (int i = 0; i < V; i++)
      if (!done[i] && (u == -1 || dist[i] < dist[u])) u = i;
    if (u == -1 || dist[u] == INF) break;
    done[u] = 1;
    for (int w = 0; w < V; w++)
      if (graph[u][w] > 0 && dist[u] + graph[u][w] < dist[w]) {
        dist[w] = dist[u] + graph[u][w];
        prev[w] = u;
      }
  }

  /* Bellman-Ford cross-check over the same edges */
  int bf[V];
  for (int i = 0; i < V; i++) bf[i] = INF;
  bf[0] = 0;
  for (int round = 0; round < V - 1; round++)
    for (int u = 0; u < V; u++)
      for (int w = 0; w < V; w++)
        if (graph[u][w] > 0 && bf[u] + graph[u][w] < bf[w]) bf[w] = bf[u] + graph[u][w];
  int agree = 1;
  for (int i = 0; i < V; i++)
    if (bf[i] != dist[i]) agree = 0;

  int far = 0;
  for (int i = 1; i < V; i++)
    if (dist[i] > dist[far]) far = i;

  printf("dist:");
  for (int i = 0; i < V; i++) printf(" %d", dist[i]);
  putchar('\n');
  printf("farthest=%d at %d\n", far, dist[far]);
  printf("path to %d:", far);
  int path[V], plen = 0;
  for (int cur = far; cur != -1; cur = prev[cur]) path[plen++] = cur;
  for (int i = plen - 1; i >= 0; i--) printf(" %d", path[i]);
  putchar('\n');
  printf("bf_agrees=%d\n", agree);
  return agree ? 0 : 1;
}
