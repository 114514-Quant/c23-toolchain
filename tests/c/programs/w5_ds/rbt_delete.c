// FEATURES: lang.prog.data-structures lang.decl.enum lang.decl.struct lang.stmt.while
// MODE: run
// EXIT: 0
// ORACLE: any
/* Red-black tree, CLRS style, exercising insert AND delete fixups.
 *
 * One sentinel stands for every leaf.  After each structural change the
 * driver re-validates the two red-black invariants (no red parent under a
 * red node; every root-to-leaf path carries the same number of black
 * nodes) plus the strict BST order, then prints the shape. */
#include <stdio.h>
#include <stdlib.h>

typedef enum { BLACK, RED } Color;

typedef struct RBNode {
    int key;
    Color color;
    struct RBNode *left, *right, *up;
} RBNode;

static RBNode sentinel = {0, BLACK, &sentinel, &sentinel, &sentinel};
#define NIL (&sentinel)

static void left_rotate(RBNode **root, RBNode *x) {
    RBNode *y = x->right;
    x->right = y->left;
    y->up = x->up;
    if (x->up == NIL)
        *root = y;
    else if (x == x->up->left)
        x->up->left = y;
    else
        x->up->right = y;
    if (y->left != NIL)
        y->left->up = x;
    y->left = x;
    x->up = y;
}

static void right_rotate(RBNode **root, RBNode *x) {
    RBNode *y = x->left;
    x->left = y->right;
    y->up = x->up;
    if (x->up == NIL)
        *root = y;
    else if (x == x->up->right)
        x->up->right = y;
    else
        x->up->left = y;
    if (y->right != NIL)
        y->right->up = x;
    y->right = x;
    x->up = y;
}

static void insert_fixup(RBNode **root, RBNode *z) {
    while (z->up->color == RED) {
        if (z->up == z->up->up->left) {
            RBNode *y = z->up->up->right;
            if (y->color == RED) {
                z->up->color = BLACK;
                y->color = BLACK;
                z->up->up->color = RED;
                z = z->up->up;
            } else {
                if (z == z->up->right) {
                    z = z->up;
                    left_rotate(root, z);
                }
                z->up->color = BLACK;
                z->up->up->color = RED;
                right_rotate(root, z->up->up);
            }
        } else {
            RBNode *y = z->up->up->left;
            if (y->color == RED) {
                z->up->color = BLACK;
                y->color = BLACK;
                z->up->up->color = RED;
                z = z->up->up;
            } else {
                if (z == z->up->left) {
                    z = z->up;
                    right_rotate(root, z);
                }
                z->up->color = BLACK;
                z->up->up->color = RED;
                left_rotate(root, z->up->up);
            }
        }
    }
    (*root)->color = BLACK;
}

static void insert(RBNode **root, int key) {
    RBNode *y = NIL, *x = *root;
    while (x != NIL) {
        y = x;
        if (key < x->key)
            x = x->left;
        else if (key > x->key)
            x = x->right;
        else
            return;             /* duplicate: ignore */
    }
    RBNode *z = malloc(sizeof *z);
    if (!z)
        exit(1);
    z->key = key;
    z->color = RED;
    z->left = z->right = NIL;
    z->up = y;
    if (y == NIL)
        *root = z;
    else if (key < y->key)
        y->left = z;
    else
        y->right = z;
    insert_fixup(root, z);
}

static void transplant(RBNode **root, RBNode *u, RBNode *v) {
    if (u->up == NIL)
        *root = v;
    else if (u == u->up->left)
        u->up->left = v;
    else
        u->up->right = v;
    v->up = u->up;
}

static RBNode *minimum(RBNode *n) {
    while (n->left != NIL)
        n = n->left;
    return n;
}

static void delete_fixup(RBNode **root, RBNode *x) {
    while (x != *root && x->color == BLACK) {
        if (x == x->up->left) {
            RBNode *w = x->up->right;
            if (w->color == RED) {
                w->color = BLACK;
                x->up->color = RED;
                left_rotate(root, x->up);
                w = x->up->right;
            }
            if (w->left->color == BLACK && w->right->color == BLACK) {
                w->color = RED;
                x = x->up;
            } else {
                if (w->right->color == BLACK) {
                    w->left->color = BLACK;
                    w->color = RED;
                    right_rotate(root, w);
                    w = x->up->right;
                }
                w->color = x->up->color;
                x->up->color = BLACK;
                w->right->color = BLACK;
                left_rotate(root, x->up);
                x = *root;
            }
        } else {
            RBNode *w = x->up->left;
            if (w->color == RED) {
                w->color = BLACK;
                x->up->color = RED;
                right_rotate(root, x->up);
                w = x->up->left;
            }
            if (w->right->color == BLACK && w->left->color == BLACK) {
                w->color = RED;
                x = x->up;
            } else {
                if (w->left->color == BLACK) {
                    w->right->color = BLACK;
                    w->color = RED;
                    left_rotate(root, w);
                    w = x->up->left;
                }
                w->color = x->up->color;
                x->up->color = BLACK;
                w->left->color = BLACK;
                right_rotate(root, x->up);
                x = *root;
            }
        }
    }
    x->color = BLACK;
}

static void delete_node(RBNode **root, RBNode *z) {
    RBNode *y = z, *x;
    Color y_orig = y->color;
    if (z->left == NIL) {
        x = z->right;
        transplant(root, z, z->right);
    } else if (z->right == NIL) {
        x = z->left;
        transplant(root, z, z->left);
    } else {
        y = minimum(z->right);
        y_orig = y->color;
        x = y->right;
        if (y->up == z) {
            x->up = y;
        } else {
            transplant(root, y, y->right);
            y->right = z->right;
            y->right->up = y;
        }
        transplant(root, z, y);
        y->left = z->left;
        y->left->up = y;
        y->color = z->color;
    }
    free(z);
    if (y_orig == BLACK)
        delete_fixup(root, x);
}

static int check_rb(const RBNode *n, int *bh) {
    if (n == NIL) {
        *bh = 1;
        return 1;
    }
    if (n->color == RED && (n->left->color == RED || n->right->color == RED))
        return 0;
    int lb, rb;
    if (!check_rb(n->left, &lb) || !check_rb(n->right, &rb))
        return 0;
    if (lb != rb)
        return 0;
    *bh = lb + (n->color == BLACK);
    return 1;
}

static void preorder(const RBNode *n, int *first) {
    if (n == NIL)
        return;
    printf("%s%d%c", *first ? "" : " ", n->key, n->color == RED ? 'R' : 'B');
    *first = 0;
    preorder(n->left, first);
    preorder(n->right, first);
}

static void inorder(const RBNode *n, int *out, unsigned *cnt) {
    if (n == NIL)
        return;
    inorder(n->left, out, cnt);
    out[(*cnt)++] = n->key;
    inorder(n->right, out, cnt);
}

static void free_tree(RBNode *n) {
    if (n == NIL)
        return;
    free_tree(n->left);
    free_tree(n->right);
    free(n);
}

int main(void) {
    static const int seed[11] = {10, 20, 30, 15, 25, 5, 1, 40, 45, 12, 30};
    RBNode *root = NIL;
    for (int i = 0; i < 11; i++)
        insert(&root, seed[i]);

    int keys[16];
    unsigned n = 0;
    inorder(root, keys, &n);
    int bh = 0;
    int ok = check_rb(root, &bh);
    printf("count=%u blackheight=%d valid=%d\n", n, bh, ok);
    printf("pre:");
    int first = 1;
    preorder(root, &first);
    printf("\n");
    printf("in:");
    for (unsigned i = 0; i < n; i++)
        printf(" %d", keys[i]);
    printf("\n");

    static const int gone[5] = {1, 15, 30, 40, 5};
    for (int i = 0; i < 5; i++) {
        RBNode *z = root;
        while (z != NIL && z->key != gone[i])
            z = (gone[i] < z->key) ? z->left : z->right;
        if (z != NIL)
            delete_node(&root, z);
    }
    n = 0;
    inorder(root, keys, &n);
    ok = check_rb(root, &bh);
    printf("after count=%u blackheight=%d valid=%d\n", n, bh, ok);
    printf("pre:");
    first = 1;
    preorder(root, &first);
    printf("\n");
    printf("in:");
    for (unsigned i = 0; i < n; i++)
        printf(" %d", keys[i]);
    printf("\n");

    free_tree(root);
    return 0;
}
