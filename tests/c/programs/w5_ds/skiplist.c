// FEATURES: lang.prog.data-structures lang.decl.struct lang.expr.subscript lang.stmt.while
// MODE: run
// EXIT: 0
// ORACLE: any
/* Skip list with deterministic pseudo-random levels: insert, search with
 * per-query comparison counts, delete, and per-level statistics.  The
 * random level comes from a fixed LCG, so the shape is reproducible. */
#include <stdio.h>
#include <stdlib.h>

#define MAX_LVL 6

typedef struct Node {
    int key;
    struct Node *fwd[MAX_LVL];
} Node;

static Node head;
static int level = 1;
static unsigned lcg = 20260227u;
static long probes;

static int next_lvl(void) {
    int lvl = 1;
    for (;;) {
        lcg = lcg * 1103515245u + 12345u;
        if ((lcg >> 16) & 3u)
            break;
        if (lvl == MAX_LVL)
            break;
        lvl++;
    }
    return lvl;
}

static Node *make(int key) {
    Node *n = malloc(sizeof *n);
    if (!n)
        exit(1);
    n->key = key;
    for (int i = 0; i < MAX_LVL; i++)
        n->fwd[i] = 0;
    return n;
}

static void skl_insert(int key) {
    Node *update[MAX_LVL];
    Node *x = &head;
    for (int i = level - 1; i >= 0; i--) {
        while (x->fwd[i] && x->fwd[i]->key < key)
            x = x->fwd[i];
        update[i] = x;
    }
    x = x->fwd[0];
    if (x && x->key == key)
        return;                 /* already present */
    int lvl = next_lvl();
    if (lvl > level) {
        for (int i = level; i < lvl; i++)
            update[i] = &head;
        level = lvl;
    }
    Node *n = make(key);
    for (int i = 0; i < lvl; i++) {
        n->fwd[i] = update[i]->fwd[i];
        update[i]->fwd[i] = n;
    }
}

static int skl_find(int key) {
    Node *x = &head;
    int cmp = 0;
    for (int i = level - 1; i >= 0; i--)
        while (x->fwd[i] && x->fwd[i]->key <= key) {
            x = x->fwd[i];
            cmp++;
            if (x->key == key) {
                probes += cmp;
                return 1;
            }
        }
    probes += cmp;
    return 0;
}

static int skl_remove(int key) {
    Node *update[MAX_LVL];
    Node *x = &head;
    for (int i = level - 1; i >= 0; i--) {
        while (x->fwd[i] && x->fwd[i]->key < key)
            x = x->fwd[i];
        update[i] = x;
    }
    x = x->fwd[0];
    if (!x || x->key != key)
        return 0;
    for (int i = 0; i < level; i++)
        if (update[i]->fwd[i] == x)
            update[i]->fwd[i] = x->fwd[i];
    free(x);
    while (level > 1 && !head.fwd[level - 1])
        level--;
    return 1;
}

int main(void) {
    static const int keys[18] = {5, 2, 9, 1, 7, 3, 8, 6, 4, 15, 12, 19, 11, 17, 13, 20, 10, 14};
    for (int i = 0; i < 18; i++)
        skl_insert(keys[i]);
    skl_insert(7);              /* duplicate: ignored */

    /* level occupancy */
    for (int i = 0; i < MAX_LVL; i++) {
        int c = 0;
        for (Node *x = head.fwd[i]; x; x = x->fwd[i])
            c++;
        printf("lvl%d=%d\n", i, c);
    }
    printf("level=%d\n", level);

    /* sorted walk at level 0 */
    printf("walk:");
    for (Node *x = head.fwd[0]; x; x = x->fwd[0])
        printf(" %d", x->key);
    printf("\n");

    static const int q[8] = {1, 7, 14, 20, 0, 16, 9, 21};
    int found = 0;
    for (int i = 0; i < 8; i++) {
        int r = skl_find(q[i]);
        found += r;
        printf("find(%d)=%d\n", q[i], r);
    }
    printf("found=%d probes=%ld\n", found, probes);

    int removed = 0;
    static const int gone[6] = {1, 9, 15, 20, 7, 42};
    for (int i = 0; i < 6; i++)
        removed += skl_remove(gone[i]);
    printf("removed=%d level=%d\n", removed, level);
    printf("walk:");
    for (Node *x = head.fwd[0]; x; x = x->fwd[0])
        printf(" %d", x->key);
    printf("\n");

    /* verify sortedness after deletions */
    int ok = 1;
    Node *prev = head.fwd[0];
    if (prev)
        for (Node *x = prev->fwd[0]; x; x = x->fwd[0]) {
            if (x->key <= prev->key)
                ok = 0;
            prev = x;
        }
    printf("sorted=%d\n", ok);
    return 0;
}
