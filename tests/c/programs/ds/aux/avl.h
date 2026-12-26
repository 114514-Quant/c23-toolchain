#ifndef AVL_H
#define AVL_H

/* AVL tree of int keys (duplicates ignored). height of a leaf = 1. */
typedef struct AvlNode {
  int key;
  int height;
  struct AvlNode *l, *r;
} AvlNode;

AvlNode *avl_insert(AvlNode *root, int key);
int avl_height(const AvlNode *n);   /* 0 for empty */
int avl_balance(const AvlNode *n);  /* height(l) - height(r) */
unsigned avl_count(const AvlNode *n);
void avl_inorder(const AvlNode *n, int *out, unsigned *n_out);
void avl_preorder_bf(const AvlNode *n, int *keys, int *bfs, unsigned *n_out);
void avl_free(AvlNode *n);

#endif
