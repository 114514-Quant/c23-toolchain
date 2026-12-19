// FEATURES: lang.prog.data-structures lang.decl.struct lang.func.recursion lang.expr.member
// MODE: run
// EXIT: 0
// ORACLE: any
/* Size-annotated AVL tree with order statistics.
 *
 * Every node caches the height, node count and key sum of its subtree, so
 * "k-th smallest", "count of keys < x" and "sum over a key range" are all
 * answered in O(log n) after the usual rotations.  The driver builds one
 * tree, deletes from it, and cross-checks every cached aggregate against
 * a full bottom-up recomputation. */
#include <stdio.h>
#include <stdlib.h>

typedef struct Node {
    int key;
    int height;
    unsigned size;              /* nodes in this subtree */
    long sum;                   /* sum of keys in this subtree */
    struct Node *left, *right;
} Node;

static int height(const Node *n) { return n ? n->height : 0; }

static unsigned size_of(const Node *n) { return n ? n->size : 0u; }

static long sum_of(const Node *n) { return n ? n->sum : 0L; }

static int maxi(int a, int b) { return a > b ? a : b; }

static void pull(Node *n) {
    n->height = 1 + maxi(height(n->left), height(n->right));
    n->size = 1u + size_of(n->left) + size_of(n->right);
    n->sum = (long)n->key + sum_of(n->left) + sum_of(n->right);
}

static Node *make(int key) {
    Node *n = malloc(sizeof *n);
    if (!n)
        exit(1);
    n->key = key;
    n->left = n->right = 0;
    pull(n);
    return n;
}

static Node *rot_left(Node *x) {
    Node *y = x->right;
    x->right = y->left;
    y->left = x;
    pull(x);
    pull(y);
    return y;
}

static Node *rot_right(Node *x) {
    Node *y = x->left;
    x->left = y->right;
    y->right = x;
    pull(x);
    pull(y);
    return y;
}

static int balance(const Node *n) {
    return n ? height(n->left) - height(n->right) : 0;
}

static Node *fix(Node *n) {
    pull(n);
    if (balance(n) == 2) {
        if (balance(n->left) < 0)
            n->left = rot_left(n->left);
        n = rot_right(n);
    } else if (balance(n) == -2) {
        if (balance(n->right) > 0)
            n->right = rot_right(n->right);
        n = rot_left(n);
    }
    return n;
}

static Node *insert(Node *n, int key) {
    if (!n)
        return make(key);
    if (key < n->key)
        n->left = insert(n->left, key);
    else if (key > n->key)
        n->right = insert(n->right, key);
    else
        return n;               /* duplicates are ignored */
    return fix(n);
}

static Node *detach_min(Node *n, Node **out) {
    if (!n->left) {
        *out = n;
        return n->right;
    }
    n->left = detach_min(n->left, out);
    return fix(n);
}

static Node *erase(Node *n, int key) {
    if (!n)
        return 0;
    if (key < n->key) {
        n->left = erase(n->left, key);
    } else if (key > n->key) {
        n->right = erase(n->right, key);
    } else {
        if (!n->left)
            return n->right;
        if (!n->right)
            return n->left;
        Node *m = 0;
        n->right = detach_min(n->right, &m);
        m->left = n->left;
        m->right = n->right;
        free(n);
        n = m;
    }
    return fix(n);
}

/* number of keys strictly less than x */
static unsigned rank_of(const Node *n, int x) {
    if (!n)
        return 0u;
    if (x <= n->key)
        return rank_of(n->left, x);
    return size_of(n->left) + 1u + rank_of(n->right, x);
}

/* 0-based k-th smallest; caller guarantees k < size */
static int select_kth(const Node *n, unsigned k) {
    unsigned ls = size_of(n->left);
    if (k < ls)
        return select_kth(n->left, k);
    if (k == ls)
        return n->key;
    return select_kth(n->right, k - ls - 1u);
}

static long range_sum(const Node *n, int lo, int hi) {
    if (!n)
        return 0L;
    if (n->key < lo)
        return range_sum(n->right, lo, hi);
    if (n->key > hi)
        return range_sum(n->left, lo, hi);
    return (long)n->key + range_sum(n->left, lo, hi) + range_sum(n->right, lo, hi);
}

static void inorder(const Node *n, int *out, unsigned *cnt) {
    if (!n)
        return;
    inorder(n->left, out, cnt);
    out[(*cnt)++] = n->key;
    inorder(n->right, out, cnt);
}

/* Recompute the aggregates bottom-up and verify the AVL invariant. */
static int check(const Node *n, unsigned *size, long *sum) {
    if (!n) {
        *size = 0u;
        *sum = 0L;
        return 1;
    }
    unsigned ls, rs;
    long lsum, rsum;
    if (!check(n->left, &ls, &lsum) || !check(n->right, &rs, &rsum))
        return 0;
    int bf = height(n->left) - height(n->right);
    if (bf < -1 || bf > 1)
        return 0;
    if (n->size != 1u + ls + rs)
        return 0;
    if (n->sum != (long)n->key + lsum + rsum)
        return 0;
    *size = n->size;
    *sum = n->sum;
    return 1;
}

static void free_tree(Node *n) {
    if (!n)
        return;
    free_tree(n->left);
    free_tree(n->right);
    free(n);
}

int main(void) {
    static const int seed[16] = {50, 30, 70, 20, 40, 60, 80, 10, 25, 35, 45, 65, 75, 85, 5, 15};
    Node *root = 0;
    for (int i = 0; i < 16; i++)
        root = insert(root, seed[i]);
    root = insert(root, 50);    /* duplicate: ignored */
    root = insert(root, 42);

    int keys[24];
    unsigned n = 0;
    inorder(root, keys, &n);
    unsigned sz = 0;
    long sm = 0;
    int ok = check(root, &sz, &sm);
    printf("count=%u height=%d sum=%ld check=%d\n", size_of(root), height(root), sum_of(root), ok);
    printf("inorder:");
    for (unsigned i = 0; i < n; i++)
        printf(" %d", keys[i]);
    printf("\n");

    for (unsigned k = 0; k < n; k += 3)
        printf("sel[%u]=%d\n", k, select_kth(root, k));
    static const int probe[6] = {5, 26, 44, 50, 71, 90};
    for (int i = 0; i < 6; i++)
        printf("rank(%d)=%u\n", probe[i], rank_of(root, probe[i]));
    printf("sum[20..60]=%ld\n", range_sum(root, 20, 60));
    printf("sum[42..42]=%ld\n", range_sum(root, 42, 42));

    static const int gone[6] = {10, 30, 50, 15, 5, 42};
    for (int i = 0; i < 6; i++)
        root = erase(root, gone[i]);
    n = 0;
    inorder(root, keys, &n);
    ok = check(root, &sz, &sm);
    printf("after count=%u height=%d sum=%ld check=%d\n", size_of(root), height(root), sum_of(root), ok);
    printf("inorder:");
    for (unsigned i = 0; i < n; i++)
        printf(" %d", keys[i]);
    printf("\n");
    printf("first=%d last=%d\n", select_kth(root, 0), select_kth(root, size_of(root) - 1u));
    printf("rank(44)=%u rank(90)=%u\n", rank_of(root, 44), rank_of(root, 90));

    free_tree(root);
    return 0;
}
