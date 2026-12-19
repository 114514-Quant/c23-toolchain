// FEATURES: lang.prog.data-structures lang.prog.multi-file lang.decl.struct lang.func.recursion
// MODE: run
// EXIT: 0
// ORACLE: any
// FILES: aux/avl.c
// AVL tree in a separate translation unit (aux/avl.c): rotations keep it balanced.
#include <stdio.h>

#include "aux/avl.h"

int main(void) {
  static const int first[6] = {10, 20, 30, 40, 50, 25};
  static const int second[2] = {5, 1};
  int out[16];
  unsigned n;

  AvlNode *t = 0;
  for (unsigned i = 0; i < 6; i++)
    t = avl_insert(t, first[i]);

  printf("phase1 count=%u height=%d\n", avl_count(t), avl_height(t));
  n = 0;
  avl_inorder(t, out, &n);
  printf("inorder:");
  for (unsigned i = 0; i < n; i++)
    printf(" %d", out[i]);
  printf("\n");
  unsigned m = 0;
  avl_preorder_bf(t, out, out + 8, &m);
  printf("pre:");
  for (unsigned i = 0; i < m; i++)
    printf(" %d:%d", out[i], out[8 + i]);
  printf("\n");

  t = avl_insert(t, 30); /* duplicate must be ignored */
  printf("after dup count=%u\n", avl_count(t));

  for (unsigned i = 0; i < 2; i++)
    t = avl_insert(t, second[i]);
  printf("phase2 count=%u height=%d\n", avl_count(t), avl_height(t));
  n = 0;
  avl_inorder(t, out, &n);
  printf("inorder:");
  for (unsigned i = 0; i < n; i++)
    printf(" %d", out[i]);
  printf("\n");
  m = 0;
  avl_preorder_bf(t, out, out + 8, &m);
  printf("pre:");
  for (unsigned i = 0; i < m; i++)
    printf(" %d:%d", out[i], out[8 + i]);
  printf("\n");

  avl_free(t);
  return 0;
}
