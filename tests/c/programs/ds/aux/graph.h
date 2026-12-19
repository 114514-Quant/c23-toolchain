#ifndef GRAPH_H
#define GRAPH_H

/* directed graph over n vertices with adjacency lists (insertion order) */
typedef struct Graph Graph;

Graph *g_create(unsigned n);
void g_add_edge(Graph *g, unsigned u, unsigned v);
unsigned g_nvertices(const Graph *g);
unsigned g_degree(const Graph *g, unsigned u);
unsigned g_neighbor(const Graph *g, unsigned u, unsigned i);
/* BFS from src: order[] = visit order, dist[] = -1 when unreachable; returns visited count */
unsigned g_bfs(const Graph *g, unsigned src, unsigned *order, int *dist);
/* DFS preorder from src (iterative, neighbors in insertion order) */
unsigned g_dfs(const Graph *g, unsigned src, unsigned *order);
/* Kahn topological sort, smallest ready vertex first; returns count written
   (0 when the graph has a cycle) */
unsigned g_topo(const Graph *g, unsigned *order);
int g_has_cycle(const Graph *g);
void g_destroy(Graph *g);

#endif
