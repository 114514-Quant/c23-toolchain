#include "avl.h"

#include <stdlib.h>

static int hgt(const AvlNode *n) { return n ? n->height : 0; }

static int maxi(int a, int b) { return a > b ? a : b; }

static void upd(AvlNode *n) { n->height = 1 + maxi(hgt(n->l), hgt(n->r)); }

static AvlNode *rot_left(AvlNode *x) {
  AvlNode *y = x->r;
  x->r = y->l;
  y->l = x;
  upd(x);
  upd(y);
  return y;
}

static AvlNode *rot_right(AvlNode *x) {
  AvlNode *y = x->l;
  x->l = y->r;
  y->r = x;
  upd(x);
  upd(y);
  return y;
}

AvlNode *avl_insert(AvlNode *n, int key) {
  if (!n) {
    AvlNode *t = malloc(sizeof *t);
    if (!t)
      exit(1);
    t->key = key;
    t->height = 1;
    t->l = t->r = 0;
    return t;
  }
  if (key < n->key)
    n->l = avl_insert(n->l, key);
  else if (key > n->key)
    n->r = avl_insert(n->r, key);
  else
    return n; /* duplicate */
  upd(n);
  int bf = hgt(n->l) - hgt(n->r);
  if (bf > 1 && key < n->l->key)
    return rot_right(n); /* LL */
  if (bf < -1 && key > n->r->key)
    return rot_left(n); /* RR */
  if (bf > 1) {         /* LR */
    n->l = rot_left(n->l);
    return rot_right(n);
  }
  if (bf < -1) { /* RL */
    n->r = rot_right(n->r);
    return rot_left(n);
  }
  return n;
}

int avl_height(const AvlNode *n) { return hgt(n); }

int avl_balance(const AvlNode *n) { return n ? hgt(n->l) - hgt(n->r) : 0; }

unsigned avl_count(const AvlNode *n) { return n ? 1u + avl_count(n->l) + avl_count(n->r) : 0u; }

void avl_inorder(const AvlNode *n, int *out, unsigned *n_out) {
  if (n) {
    avl_inorder(n->l, out, n_out);
    out[(*n_out)++] = n->key;
    avl_inorder(n->r, out, n_out);
  }
}

void avl_preorder_bf(const AvlNode *n, int *keys, int *bfs, unsigned *n_out) {
  if (n) {
    keys[*n_out] = n->key;
    bfs[*n_out] = hgt(n->l) - hgt(n->r);
    (*n_out)++;
    avl_preorder_bf(n->l, keys, bfs, n_out);
    avl_preorder_bf(n->r, keys, bfs, n_out);
  }
}

void avl_free(AvlNode *n) {
  if (n) {
    avl_free(n->l);
    avl_free(n->r);
    free(n);
  }
}
