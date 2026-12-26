// FEATURES: lang.prog.data-structures lang.decl.struct lang.func.recursion lang.expr.subscript
// MODE: run
// EXIT: 0
// ORACLE: any
/* Union-find with path compression and union by rank, driving Kruskal's
 * minimum spanning tree over a fixed 10-node graph.
 *
 * The driver sorts the edge list with insertion sort, grows the MST while
 * counting the edges each find() had to traverse, then verifies the total
 * weight against Prim's algorithm computed in the same program. */
#include <stdio.h>

#define N 10
#define E 16

typedef struct {
    int a, b, w;
} Edge;

static const Edge edges[E] = {
    {0, 1, 4}, {0, 7, 8}, {1, 2, 8}, {1, 7, 11}, {2, 3, 7}, {2, 8, 2},
    {2, 5, 4}, {3, 4, 9}, {3, 5, 14}, {4, 5, 10}, {5, 6, 2}, {6, 7, 1},
    {6, 8, 6}, {7, 8, 7}, {3, 9, 5}, {8, 9, 3}
};

static int up[N];
static int rnk[N];
static int steps;               /* total parent hops across all finds */

static int find(int x) {
    while (up[x] != x) {
        up[x] = up[up[x]];      /* path halving */
        x = up[x];
        steps++;
    }
    return x;
}

static int unite(int a, int b) {
    int ra = find(a), rb = find(b);
    if (ra == rb)
        return 0;
    if (rnk[ra] < rnk[rb]) {
        int t = ra;
        ra = rb;
        rb = t;
    }
    up[rb] = ra;
    if (rnk[ra] == rnk[rb])
        rnk[ra]++;
    return 1;
}

int main(void) {
    /* insertion sort by weight (stable) */
    Edge sorted[E];
    for (int i = 0; i < E; i++)
        sorted[i] = edges[i];
    for (int i = 1; i < E; i++) {
        Edge key = sorted[i];
        int j = i - 1;
        while (j >= 0 && sorted[j].w > key.w) {
            sorted[j + 1] = sorted[j];
            j--;
        }
        sorted[j + 1] = key;
    }

    for (int i = 0; i < N; i++) {
        up[i] = i;
        rnk[i] = 0;
    }

    Edge mst[N - 1];
    int cnt = 0;
    long total = 0;
    for (int i = 0; i < E && cnt < N - 1; i++)
        if (unite(sorted[i].a, sorted[i].b)) {
            mst[cnt++] = sorted[i];
            total += sorted[i].w;
        }

    printf("mst edges=%d weight=%ld\n", cnt, total);
    for (int i = 0; i < cnt; i++)
        printf("  %d-%d w=%d\n", mst[i].a, mst[i].b, mst[i].w);

    /* Prim cross-check: grow from node 0 over the adjacency matrix */
    static const long W[N][N] = {
        {0, 4, 0, 0, 0, 0, 0, 8, 0, 0},
        {4, 0, 8, 0, 0, 0, 0, 11, 0, 0},
        {0, 8, 0, 7, 0, 4, 0, 0, 2, 0},
        {0, 0, 7, 0, 9, 14, 0, 0, 0, 5},
        {0, 0, 0, 9, 0, 10, 0, 0, 0, 0},
        {0, 0, 4, 14, 10, 0, 2, 0, 0, 0},
        {0, 0, 0, 0, 0, 2, 0, 1, 6, 0},
        {8, 11, 0, 0, 0, 0, 1, 0, 7, 0},
        {0, 0, 2, 0, 0, 0, 6, 7, 0, 3},
        {0, 0, 0, 5, 0, 0, 0, 0, 3, 0}
    };
    long key[N];
    int in[N];
    for (int i = 0; i < N; i++) {
        key[i] = 1 << 20;
        in[i] = 0;
    }
    key[0] = 0;
    long ptotal = 0;
    for (int round = 0; round < N; round++) {
        int best = -1;
        for (int i = 0; i < N; i++)
            if (!in[i] && (best < 0 || key[i] < key[best]))
                best = i;
        in[best] = 1;
        ptotal += key[best];
        for (int v = 0; v < N; v++)
            if (W[best][v] && !in[v] && W[best][v] < key[v])
                key[v] = W[best][v];
    }
    printf("prim=%ld kruskal=%ld agree=%d\n", ptotal, total, ptotal == total);
    printf("find steps=%d\n", steps);

    /* connectivity audit */
    int comps = 0;
    for (int i = 0; i < N; i++)
        if (find(i) == i)
            comps++;
    printf("components=%d\n", comps);
    return 0;
}
