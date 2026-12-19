#include "rb.h"

#include <stdlib.h>

typedef enum { RED, BLACK } Color;

typedef struct RBNode {
  int key;
  Color color;
  struct RBNode *l, *r, *p;
} RBNode;

struct RBTree {
  RBNode nil;
  RBNode *root;
  unsigned count;
};

static RBNode *node_new(int key) {
  RBNode *n = malloc(sizeof *n);
  if (!n)
    exit(1);
  n->key = key;
  n->color = RED;
  n->l = n->r = n->p = 0;
  return n;
}

RBTree *rb_create(void) {
  RBTree *t = malloc(sizeof *t);
  if (!t)
    exit(1);
  t->nil.color = BLACK;
  t->nil.l = t->nil.r = t->nil.p = &t->nil;
  t->root = &t->nil;
  t->count = 0;
  return t;
}

static void rotate_left(RBTree *t, RBNode *x) {
  RBNode *y = x->r;
  x->r = y->l;
  if (y->l != &t->nil)
    y->l->p = x;
  y->p = x->p;
  if (x->p == &t->nil)
    t->root = y;
  else if (x == x->p->l)
    x->p->l = y;
  else
    x->p->r = y;
  y->l = x;
  x->p = y;
}

static void rotate_right(RBTree *t, RBNode *x) {
  RBNode *y = x->l;
  x->l = y->r;
  if (y->r != &t->nil)
    y->r->p = x;
  y->p = x->p;
  if (x->p == &t->nil)
    t->root = y;
  else if (x == x->p->r)
    x->p->r = y;
  else
    x->p->l = y;
  y->r = x;
  x->p = y;
}

static void fixup(RBTree *t, RBNode *z) {
  while (z->p->color == RED) {
    if (z->p == z->p->p->l) {
      RBNode *y = z->p->p->r;
      if (y->color == RED) {
        z->p->color = BLACK;
        y->color = BLACK;
        z->p->p->color = RED;
        z = z->p->p;
      } else {
        if (z == z->p->r) {
          z = z->p;
          rotate_left(t, z);
        }
        z->p->color = BLACK;
        z->p->p->color = RED;
        rotate_right(t, z->p->p);
      }
    } else {
      RBNode *y = z->p->p->l;
      if (y->color == RED) {
        z->p->color = BLACK;
        y->color = BLACK;
        z->p->p->color = RED;
        z = z->p->p;
      } else {
        if (z == z->p->l) {
          z = z->p;
          rotate_right(t, z);
        }
        z->p->color = BLACK;
        z->p->p->color = RED;
        rotate_left(t, z->p->p);
      }
    }
  }
  t->root->color = BLACK;
}

void rb_insert(RBTree *t, int key) {
  /* skip duplicates */
  RBNode *cur = t->root;
  while (cur != &t->nil) {
    if (key == cur->key)
      return;
    cur = key < cur->key ? cur->l : cur->r;
  }
  RBNode *z = node_new(key);
  z->l = z->r = z->p = &t->nil;
  RBNode *y = &t->nil, *x = t->root;
  while (x != &t->nil) {
    y = x;
    x = key < x->key ? x->l : x->r;
  }
  z->p = y;
  if (y == &t->nil)
    t->root = z;
  else if (key < y->key)
    y->l = z;
  else
    y->r = z;
  t->count++;
  fixup(t, z);
}

unsigned rb_count(const RBTree *t) { return t->count; }

int rb_black_height(const RBTree *t) {
  int bh = -1;
  /* walk every path, counting blacks including the root */
  RBNode *stack[128];
  int blacks[128];
  unsigned sp = 0;
  int ok = 1;
  if (t->root == &t->nil)
    return 0;
  stack[sp] = t->root;
  blacks[sp] = t->root->color == BLACK ? 1 : 0;
  sp++;
  while (sp) {
    sp--;
    RBNode *n = stack[sp];
    int b = blacks[sp];
    if (n->l == &t->nil && n->r == &t->nil) {
      if (bh < 0)
        bh = b;
      else if (bh != b)
        ok = 0;
    }
    if (n->l != &t->nil && sp < 126) {
      stack[sp] = n->l;
      blacks[sp] = b + (n->l->color == BLACK ? 1 : 0);
      sp++;
    }
    if (n->r != &t->nil && sp < 126) {
      stack[sp] = n->r;
      blacks[sp] = b + (n->r->color == BLACK ? 1 : 0);
      sp++;
    }
  }
  return ok ? bh : -1;
}

static void inorder_rec(const RBTree *t, const RBNode *n, int *keys, char *colors,
                        unsigned *n_out) {
  if (n == &t->nil)
    return;
  inorder_rec(t, n->l, keys, colors, n_out);
  keys[*n_out] = n->key;
  colors[*n_out] = n->color == BLACK ? 'B' : 'R';
  (*n_out)++;
  inorder_rec(t, n->r, keys, colors, n_out);
}

void rb_inorder(const RBTree *t, int *keys, char *colors, unsigned *n_out) {
  *n_out = 0;
  inorder_rec(t, t->root, keys, colors, n_out);
}

int rb_root_key(const RBTree *t) { return t->root == &t->nil ? 0 : t->root->key; }

char rb_root_color(const RBTree *t) {
  return t->root == &t->nil ? '-' : (t->root->color == BLACK ? 'B' : 'R');
}

static void destroy_rec(RBTree *t, RBNode *n) {
  if (n == &t->nil)
    return;
  destroy_rec(t, n->l);
  destroy_rec(t, n->r);
  free(n);
}

void rb_destroy(RBTree *t) {
  destroy_rec(t, t->root);
  free(t);
}
