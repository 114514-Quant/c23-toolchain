// FEATURES: lang.decl.func-ptr lang.prog.multi-file
// MODE: run
// CFLAGS: -fPIC
// FILES: aux/pic22_op.c
#include <stdio.h>
extern int (*op)(int, int);
int main(void) {
  printf("%d\n", op(9, 4));
  return 0;
}
