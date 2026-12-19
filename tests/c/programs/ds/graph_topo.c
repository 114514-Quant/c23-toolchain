// FEATURES: lang.prog.data-structures lang.prog.multi-file lang.decl.struct
// MODE: run
// ORACLE: any
// FILES: aux/graph.c
// Graph traversal (BFS, DFS, topological sort) with the graph in aux/graph.c.
#include <stdio.h>

#include "aux/graph.h"

int main(void) {
  /* DAG: 0->1,0->2, 1->3,1->4,1->5, 2->4, 3->6, 4->6, 5->7 */
  Graph *g1 = g_create(8);
  g_add_edge(g1, 0, 1);
  g_add_edge(g1, 0, 2);
  g_add_edge(g1, 1, 3);
  g_add_edge(g1, 1, 4);
  g_add_edge(g1, 2, 4);
  g_add_edge(g1, 1, 5);
  g_add_edge(g1, 3, 6);
  g_add_edge(g1, 4, 6);
  g_add_edge(g1, 5, 7);

  unsigned order[8], topo[8];
  int dist[8];
  unsigned n = g_bfs(g1, 0, order, dist);
  printf("g1 bfs(%u):", n);
  for (unsigned i = 0; i < n; i++)
    printf(" %u", order[i]);
  printf("\ng1 dist:");
  for (unsigned i = 0; i < 8; i++)
    printf(" %d", dist[i]);
  printf("\n");
  n = g_dfs(g1, 0, order);
  printf("g1 dfs:");
  for (unsigned i = 0; i < n; i++)
    printf(" %u", order[i]);
  printf("\n");
  n = g_topo(g1, topo);
  printf("g1 topo(%u):", n);
  for (unsigned i = 0; i < n; i++)
    printf(" %u", topo[i]);
  printf("\n");
  printf("g1 cycle=%d\n", g_has_cycle(g1));
  g_destroy(g1);

  /* diamond: 0->1, 0->2, 2->1, 1->3, 2->3, 3->4 */
  Graph *g2 = g_create(5);
  g_add_edge(g2, 0, 1);
  g_add_edge(g2, 0, 2);
  g_add_edge(g2, 2, 1);
  g_add_edge(g2, 1, 3);
  g_add_edge(g2, 2, 3);
  g_add_edge(g2, 3, 4);
  n = g_bfs(g2, 0, order, dist);
  printf("g2 bfs(%u):", n);
  for (unsigned i = 0; i < n; i++)
    printf(" %u", order[i]);
  printf("\n");
  n = g_topo(g2, topo);
  printf("g2 topo(%u):", n);
  for (unsigned i = 0; i < n; i++)
    printf(" %u", topo[i]);
  printf("\n");
  g_destroy(g2);

  /* 3-cycle: 0->1->2->0 */
  Graph *g3 = g_create(3);
  g_add_edge(g3, 0, 1);
  g_add_edge(g3, 1, 2);
  g_add_edge(g3, 2, 0);
  printf("g3 cycle=%d topo=%u\n", g_has_cycle(g3), g_topo(g3, topo));
  g_destroy(g3);
  return 0;
}
