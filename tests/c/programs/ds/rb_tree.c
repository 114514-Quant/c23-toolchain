// FEATURES: lang.prog.data-structures lang.prog.multi-file lang.decl.struct lang.stmt.if
// MODE: run
// EXIT: 0
// ORACLE: any
// FILES: aux/rb.c
// Red-black tree in a separate translation unit (aux/rb.c): CLRS insert with fixup.
#include <stdio.h>

#include "aux/rb.h"

int main(void) {
  static const int keys[8] = {10, 20, 30, 15, 15, 25, 5, 1}; /* 15 twice: duplicate */
  RBTree *t = rb_create();
  for (unsigned i = 0; i < 8; i++)
    rb_insert(t, keys[i]);

  int k[16];
  char c[16];
  unsigned n = 0;
  rb_inorder(t, k, c, &n);
  printf("count=%u bh=%d root=%d%c\n", rb_count(t), rb_black_height(t), rb_root_key(t),
         rb_root_color(t));
  printf("inorder:");
  for (unsigned i = 0; i < n; i++)
    printf(" %d%c", k[i], c[i]);
  printf("\n");

  rb_destroy(t);
  return 0;
}
