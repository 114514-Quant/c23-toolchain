// FEATURES: lang.prog.sort lang.expr.arith lang.expr.relational lang.expr.logical
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.if lang.decl.array-declarator
// FEATURES: lang.init.designated lang.expr.subscript lang.expr.compound-assign
// EXIT: 0
// ORACLE: any
/* Topological sorting of a DAG by Kahn's algorithm, always extracting the
 * smallest-numbered ready node (deterministic).  Verifies the order is a
 * permutation in which every edge points forward, then computes the longest
 * path (in edges) through the DAG using the same order. */
#include <stdio.h>

#define N 10
#define E 16

static int edges[E][2] = {
    {0, 1}, {0, 2}, {1, 3}, {1, 4}, {2, 3}, {2, 5}, {3, 6}, {4, 6},
    {4, 7}, {5, 7}, {5, 8}, {6, 9}, {7, 9}, {8, 9}, {0, 3}, {2, 7}};

int main(void) {
  int indeg[N];
  int order[N];
  int pos[N];
  for (int i = 0; i < N; i++) indeg[i] = 0;
  for (int e = 0; e < E; e++) indeg[edges[e][1]]++;

  int placed = 0;
  for (;;) {
    int pick = -1;
    for (int i = 0; i < N; i++)
      if (indeg[i] == 0) {
        pick = i;
        break;
      }
    if (pick == -1) break;
    indeg[pick] = -1;
    order[placed++] = pick;
    for (int e = 0; e < E; e++)
      if (edges[e][0] == pick) indeg[edges[e][1]]--;
  }

  for (int i = 0; i < N; i++) pos[order[i]] = i;
  int perm_ok = placed == N;
  int forward_ok = 1;
  for (int e = 0; e < E; e++)
    if (pos[edges[e][0]] >= pos[edges[e][1]]) forward_ok = 0;

  /* longest path in edges, processed in topological order */
  int dist[N];
  for (int i = 0; i < N; i++) dist[i] = 0;
  for (int i = 0; i < N; i++)
    for (int e = 0; e < E; e++)
      if (edges[e][0] == order[i] && dist[edges[e][0]] + 1 > dist[edges[e][1]])
        dist[edges[e][1]] = dist[edges[e][0]] + 1;
  int longest = 0, far = 0;
  for (int i = 0; i < N; i++)
    if (dist[i] > longest) {
      longest = dist[i];
      far = i;
    }

  printf("order:");
  for (int i = 0; i < N; i++) printf(" %d", order[i]);
  putchar('\n');
  printf("placed=%d perm=%d forward=%d\n", placed, perm_ok, forward_ok);
  printf("longest=%d to=%d dist:", longest, far);
  for (int i = 0; i < N; i++) printf(" %d", dist[i]);
  putchar('\n');
  return perm_ok && forward_ok ? 0 : 1;
}
