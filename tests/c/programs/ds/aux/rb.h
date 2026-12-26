#ifndef RB_H
#define RB_H

/* Red-black tree (CLRS) with an internal nil sentinel. 'B' = black, 'R' = red. */
typedef struct RBTree RBTree;

RBTree *rb_create(void);
void rb_insert(RBTree *t, int key); /* duplicates ignored */
unsigned rb_count(const RBTree *t);
/* black nodes on a root->leaf path, counting the root; -1 if the tree violates the
   black-height invariant (must not happen) */
int rb_black_height(const RBTree *t);
void rb_inorder(const RBTree *t, int *keys, char *colors, unsigned *n_out);
int rb_root_key(const RBTree *t);
char rb_root_color(const RBTree *t);
void rb_destroy(RBTree *t);

#endif
