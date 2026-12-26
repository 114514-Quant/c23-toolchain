// FEATURES: lang.expr.const-expr
// Array bounds are integer constant expressions, file and block scope (C23 6.6p7)
#include <stdio.h>
int a[2 + 3];
int b[(1 << 4) - 6];
int c[sizeof(int)];
int main(void) {
  static int d['z' - 'a'];
  int x[5 * 5 - 20];
  printf("%zu %zu %zu %zu %zu\n",
         sizeof a / sizeof *a, sizeof b / sizeof *b, sizeof c / sizeof *c,
         sizeof d / sizeof *d, sizeof x / sizeof *x);
  return 0;
}
