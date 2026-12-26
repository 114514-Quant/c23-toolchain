// FEATURES: lang.prog.data-structures lang.func.recursion lang.decl.struct lang.stmt.if
// MODE: run
// EXIT: 0
// ORACLE: any
// Binary search tree: insert, find, min/max, inorder, delete (all cases), height, count.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct BN {
  int key;
  struct BN *l, *r;
} BN;

static BN *insert(BN *t, int key) {
  if (!t) {
    BN *n = malloc(sizeof *n);
    if (!n)
      exit(1);
    n->key = key;
    n->l = n->r = 0;
    return n;
  }
  if (key < t->key)
    t->l = insert(t->l, key);
  else if (key > t->key)
    t->r = insert(t->r, key);
  return t; /* duplicates ignored */
}

static bool find(const BN *t, int key) {
  while (t) {
    if (key == t->key)
      return true;
    t = key < t->key ? t->l : t->r;
  }
  return false;
}

static int min_key(const BN *t) {
  while (t->l)
    t = t->l;
  return t->key;
}

static int max_key(const BN *t) {
  while (t->r)
    t = t->r;
  return t->key;
}

/* detach the minimum node of subtree t; *min gets it, returns the new subtree root */
static BN *detach_min(BN *t, BN **min) {
  if (!t->l) {
    *min = t;
    return t->r;
  }
  t->l = detach_min(t->l, min);
  return t;
}

static BN *delete_key(BN *t, int key) {
  if (!t)
    return 0;
  if (key < t->key) {
    t->l = delete_key(t->l, key);
    return t;
  }
  if (key > t->key) {
    t->r = delete_key(t->r, key);
    return t;
  }
  BN *l = t->l, *r = t->r;
  free(t);
  if (!l)
    return r;
  if (!r)
    return l;
  BN *m;
  r = detach_min(r, &m);
  m->l = l;
  m->r = r;
  return m;
}

static void inorder(const BN *t) {
  if (t) {
    inorder(t->l);
    printf(" %d", t->key);
    inorder(t->r);
  }
}

static int height(const BN *t) {
  if (!t)
    return 0;
  int hl = height(t->l), hr = height(t->r);
  return 1 + (hl > hr ? hl : hr);
}

static unsigned count(const BN *t) { return t ? 1u + count(t->l) + count(t->r) : 0u; }

static void free_tree(BN *t) {
  if (t) {
    free_tree(t->l);
    free_tree(t->r);
    free(t);
  }
}

int main(void) {
  static const int keys[] = {50, 30, 70, 20, 40, 60, 80, 35, 45, 65, 75, 85, 10, 25};
  BN *t = 0;
  for (unsigned i = 0; i < sizeof keys / sizeof keys[0]; i++)
    t = insert(t, keys[i]);
  printf("count=%u height=%d\n", count(t), height(t));
  printf("min=%d max=%d\n", min_key(t), max_key(t));
  printf("inorder:");
  inorder(t);
  putchar('\n');
  printf("find 45=%d find 46=%d\n", find(t, 45), find(t, 46));

  t = delete_key(t, 20); /* two children */
  t = delete_key(t, 30); /* two children */
  t = delete_key(t, 70); /* two children */
  t = delete_key(t, 99); /* absent */
  printf("after del: count=%u height=%d\n", count(t), height(t));
  printf("inorder:");
  inorder(t);
  putchar('\n');
  printf("find 20=%d find 25=%d\n", find(t, 20), find(t, 25));
  free_tree(t);
  return 0;
}
