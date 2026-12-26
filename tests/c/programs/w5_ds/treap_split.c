// FEATURES: lang.prog.data-structures lang.decl.struct lang.func.recursion lang.expr.bitwise
// MODE: run
// EXIT: 0
// ORACLE: any
/* Treap (randomized binary search tree) driven through split and merge
 * instead of rotations: insert and erase are three splits and two merges,
 * range queries fall out of the same splits.  Priorities come from a fixed
 * LCG so the shape is reproducible. */
#include <stdio.h>
#include <stdlib.h>

typedef struct T {
    int key;
    unsigned pri;
    unsigned size;
    struct T *l, *r;
} T;

static unsigned lcg = 0x2545F491u;

static unsigned next_pri(void) {
    lcg = lcg * 1664525u + 1013904223u;
    return lcg;
}

static unsigned size_of(const T *t) { return t ? t->size : 0u; }

static T *node(int key) {
    T *t = malloc(sizeof *t);
    if (!t)
        exit(1);
    t->pri = next_pri();
    t->key = key;
    t->size = 1u;
    t->l = t->r = 0;
    return t;
}

static void pull(T *t) { t->size = 1u + size_of(t->l) + size_of(t->r); }

/* split by key: lo < key <= hi */
static void split(T *t, int key, T **lo, T **hi) {
    if (!t) {
        *lo = *hi = 0;
        return;
    }
    if (t->key < key) {
        *lo = t;
        split(t->r, key, &t->r, hi);
        pull(*lo);
    } else {
        *hi = t;
        split(t->l, key, lo, &t->l);
        pull(*hi);
    }
}

static T *merge(T *a, T *b) {
    if (!a)
        return b;
    if (!b)
        return a;
    if (a->pri > b->pri) {
        a->r = merge(a->r, b);
        pull(a);
        return a;
    }
    b->l = merge(a, b->l);
    pull(b);
    return b;
}

static int contains(const T *t, int key);

static T *insert(T *t, int key) {
    if (contains(t, key))
        return t;               /* duplicates are ignored */
    T *lo, *hi;
    split(t, key, &lo, &hi);
    T *mid = node(key);
    return merge(merge(lo, mid), hi);
}

static T *erase(T *t, int key) {
    T *lo, *mid, *hi;
    split(t, key, &lo, &hi);
    split(hi, key + 1, &mid, &hi);
    if (mid) {                  /* drop the leftmost node of mid */
        T *rest = mid->r;
        free(mid);
        mid = rest;
    }
    return merge(merge(lo, mid), hi);
}

static int contains(const T *t, int key) {
    while (t) {
        if (t->key == key)
            return 1;
        t = key < t->key ? t->l : t->r;
    }
    return 0;
}

static int kth(const T *t, unsigned k) {
    unsigned ls = size_of(t->l);
    if (k < ls)
        return kth(t->l, k);
    if (k == ls)
        return t->key;
    return kth(t->r, k - ls - 1u);
}

static int count_less(const T *t, int key) {
    if (!t)
        return 0;
    if (t->key >= key)
        return count_less(t->l, key);
    return 1 + (int)size_of(t->l) + count_less(t->r, key);
}

static void inorder(const T *t, int *out, unsigned *n) {
    if (!t)
        return;
    inorder(t->l, out, n);
    out[(*n)++] = t->key;
    inorder(t->r, out, n);
}

int main(void) {
    T *t = 0;
    static const int keys[16] = {20, 8, 27, 4, 12, 23, 31, 2, 6, 10, 15, 26, 33, 1, 5, 9};
    for (int i = 0; i < 16; i++)
        t = insert(t, keys[i]);
    t = insert(t, 12);          /* duplicate: ignored */

    printf("size=%u root=%d\n", size_of(t), t->key);
    int flat[20];
    unsigned n = 0;
    inorder(t, flat, &n);
    printf("in:");
    for (unsigned i = 0; i < n; i++)
        printf(" %d", flat[i]);
    printf("\n");

    static const int q[6] = {4, 12, 26, 1, 33, 7};
    for (int i = 0; i < 6; i++)
        printf("has(%d)=%d\n", q[i], contains(t, q[i]));

    t = erase(t, 4);
    t = erase(t, 27);
    t = erase(t, 1);
    n = 0;
    inorder(t, flat, &n);
    printf("after size=%u in:", size_of(t));
    for (unsigned i = 0; i < n; i++)
        printf(" %d", flat[i]);
    printf("\n");
    printf("kth[0]=%d kth[%u]=%d\n", kth(t, 0), size_of(t) - 1u, kth(t, size_of(t) - 1u));
    printf("less(10)=%d less(11)=%d\n", count_less(t, 10), count_less(t, 11));
    return 0;
}
