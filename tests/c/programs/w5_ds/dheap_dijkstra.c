// FEATURES: lang.prog.data-structures lang.decl.array-declarator lang.expr.subscript lang.stmt.for
// MODE: run
// EXIT: 0
// ORACLE: any
/* A 4-ary min-heap priority queue with decrease-key drives Dijkstra's
 * shortest-path algorithm over a fixed 9-node graph.  The resulting
 * distances are cross-checked against Bellman-Ford inside the same
 * program, and one shortest path is rebuilt from the parent links. */
#include <stdio.h>

#define V 9
#define K 4                          /* heap arity */
#define INF 1000000L

/* adjacency matrix, -1 = no edge */
static const long W[V][V] = {
    {-1,  7,  9, -1, -1, 14, -1, -1, -1},
    { 7, -1, 10, 15, -1, -1, -1, -1, -1},
    { 9, 10, -1, 11, -1,  2, -1, -1, -1},
    {-1, 15, 11, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1,  9, -1, -1,  5},
    {14, -1,  2, -1,  9, -1,  5, -1, -1},
    {-1, -1, -1, -1, -1,  5, -1,  4,  8},
    {-1, -1, -1, -1, -1, -1,  4, -1,  4},
    {-1, -1, -1, -1,  5, -1,  8,  4, -1}
};

static long dist[V];
static int parent[V];
static int heap[V], hpos[V], hsize;
static int pushes, pops, decreases;

static void sift_up(int i) {
    int v = heap[i];
    while (i > 0) {
        int p = (i - 1) / K;
        if (dist[heap[p]] <= dist[v])
            break;
        heap[i] = heap[p];
        hpos[heap[i]] = i;
        i = p;
    }
    heap[i] = v;
    hpos[v] = i;
}

static void sift_down(int i) {
    for (;;) {
        int lo = i, c0 = K * i + 1;
        for (int c = c0; c < c0 + K && c < hsize; c++)
            if (dist[heap[c]] < dist[heap[lo]])
                lo = c;
        if (lo == i)
            break;
        int t = heap[i];
        heap[i] = heap[lo];
        heap[lo] = t;
        hpos[heap[i]] = i;
        hpos[heap[lo]] = lo;
        i = lo;
    }
}

static void heap_push(int v) {
    heap[hsize] = v;
    hpos[v] = hsize;
    hsize++;
    pushes++;
    sift_up(hsize - 1);
}

static int heap_pop(void) {
    int top = heap[0];
    hpos[top] = -1;
    hsize--;
    pops++;
    if (hsize > 0) {
        heap[0] = heap[hsize];
        hpos[heap[0]] = 0;
        sift_down(0);
    }
    return top;
}

static void decrease_key(int v) {
    if (hpos[v] >= 0) {
        decreases++;
        sift_up(hpos[v]);
    } else {
        heap_push(v);
    }
}

int main(void) {
    /* Bellman-Ford reference */
    long bd[V];
    for (int i = 0; i < V; i++)
        bd[i] = INF;
    bd[0] = 0;
    for (int round = 0; round < V - 1; round++)
        for (int u = 0; u < V; u++)
            for (int v = 0; v < V; v++) {
                if (W[u][v] < 0 || bd[u] == INF)
                    continue;
                if (bd[u] + W[u][v] < bd[v])
                    bd[v] = bd[u] + W[u][v];
            }

    /* Dijkstra with a 4-ary heap */
    for (int i = 0; i < V; i++)
        dist[i] = INF;
    for (int i = 0; i < V; i++) {
        dist[i] = INF;
        hpos[i] = -1;
    }
    dist[0] = 0;
    parent[0] = -1;
    heap_push(0);
    int order[V], oi = 0;
    while (hsize > 0) {
        int u = heap_pop();
        order[oi++] = u;
        for (int v = 0; v < V; v++) {
            if (W[u][v] < 0)
                continue;
            if (dist[u] + W[u][v] < dist[v]) {
                dist[v] = dist[u] + W[u][v];
                parent[v] = u;
                decrease_key(v);
            }
        }
    }

    for (int i = 0; i < V; i++)
        printf("d[%d]=%ld (bf %ld)\n", i, dist[i], bd[i]);
    int match = 1;
    for (int i = 0; i < V; i++)
        if (dist[i] != bd[i])
            match = 0;
    printf("match=%d pushes=%d pops=%d decreases=%d\n", match, pushes, pops, decreases);
    printf("order:");
    for (int i = 0; i < V; i++)
        printf(" %d", order[i]);
    printf("\n");

    /* rebuild the shortest path 0 -> 8 from the parent links */
    int path[V], plen = 0;
    for (int v = 8; v >= 0; v = parent[v])
        path[plen++] = v;
    printf("path:");
    for (int i = plen - 1; i >= 0; i--)
        printf("%d%c", path[i], i ? ' ' : '\n');
    return 0;
}
