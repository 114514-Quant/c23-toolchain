#include "graph.h"

#include <stdlib.h>

struct Graph {
  unsigned n;
  unsigned *deg;
  unsigned *cap;
  unsigned **adj;
};

Graph *g_create(unsigned n) {
  Graph *g = malloc(sizeof *g);
  if (!g)
    exit(1);
  g->n = n;
  g->deg = calloc(n, sizeof *g->deg);
  g->cap = calloc(n, sizeof *g->cap);
  g->adj = calloc(n, sizeof *g->adj);
  if (!g->deg || !g->cap || !g->adj)
    exit(1);
  return g;
}

void g_add_edge(Graph *g, unsigned u, unsigned v) {
  if (u >= g->n || v >= g->n)
    return;
  if (g->deg[u] == g->cap[u]) {
    unsigned nc = g->cap[u] ? g->cap[u] * 2 : 4;
    unsigned *na = realloc(g->adj[u], (size_t)nc * sizeof *na);
    if (!na)
      exit(1);
    g->adj[u] = na;
    g->cap[u] = nc;
  }
  g->adj[u][g->deg[u]++] = v;
}

unsigned g_nvertices(const Graph *g) { return g->n; }

unsigned g_degree(const Graph *g, unsigned u) { return g->deg[u]; }

unsigned g_neighbor(const Graph *g, unsigned u, unsigned i) { return g->adj[u][i]; }

unsigned g_bfs(const Graph *g, unsigned src, unsigned *order, int *dist) {
  for (unsigned i = 0; i < g->n; i++)
    dist[i] = -1;
  unsigned *q = malloc((size_t)g->n * sizeof *q);
  if (!q)
    exit(1);
  unsigned head = 0, tail = 0, cnt = 0;
  dist[src] = 0;
  q[tail++] = src;
  while (head < tail) {
    unsigned u = q[head++];
    order[cnt++] = u;
    for (unsigned i = 0; i < g->deg[u]; i++) {
      unsigned v = g->adj[u][i];
      if (dist[v] < 0) {
        dist[v] = (int)dist[u] + 1;
        q[tail++] = v;
      }
    }
  }
  free(q);
  return cnt;
}

unsigned g_dfs(const Graph *g, unsigned src, unsigned *order) {
  unsigned *stack = malloc((size_t)g->n * g->n * sizeof *stack);
  unsigned *it = calloc(g->n, sizeof *it);
  unsigned char *seen = calloc(g->n, 1);
  unsigned char *done = calloc(g->n, 1);
  if (!stack || !it || !seen || !done)
    exit(1);
  unsigned sp = 0, cnt = 0;
  stack[sp++] = src;
  seen[src] = 1;
  while (sp) {
    unsigned u = stack[sp - 1];
    if (!done[u]) {
      order[cnt++] = u;
      done[u] = 1;
    }
    if (it[u] < g->deg[u]) {
      unsigned v = g->adj[u][it[u]++];
      if (!seen[v]) {
        seen[v] = 1;
        stack[sp++] = v;
      }
    } else {
      sp--;
    }
  }
  free(stack);
  free(it);
  free(seen);
  free(done);
  return cnt;
}

unsigned g_topo(const Graph *g, unsigned *order) {
  int *indeg = calloc(g->n, sizeof *indeg);
  unsigned char *used = calloc(g->n, 1);
  if (!indeg || !used)
    exit(1);
  for (unsigned u = 0; u < g->n; u++)
    for (unsigned i = 0; i < g->deg[u]; i++)
      indeg[g->adj[u][i]]++;
  unsigned cnt = 0;
  for (;;) {
    int pick = -1;
    for (unsigned v = 0; v < g->n; v++) {
      if (!used[v] && indeg[v] == 0) {
        pick = (int)v;
        break;
      }
    }
    if (pick < 0)
      break;
    used[pick] = 1;
    order[cnt++] = (unsigned)pick;
    for (unsigned i = 0; i < g->deg[pick]; i++)
      indeg[g->adj[pick][i]]--;
  }
  free(indeg);
  free(used);
  return cnt;
}

int g_has_cycle(const Graph *g) {
  unsigned *order = malloc((size_t)g->n * sizeof *order);
  if (!order)
    exit(1);
  unsigned cnt = g_topo(g, order);
  free(order);
  return cnt != g->n;
}

void g_destroy(Graph *g) {
  for (unsigned i = 0; i < g->n; i++)
    free(g->adj[i]);
  free(g->adj);
  free(g->deg);
  free(g->cap);
  free(g);
}
