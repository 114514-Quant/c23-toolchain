// FEATURES: lang.expr.const-expr
// logical/relational operators fold in integer constant expressions (array dims)
#include <stdio.h>
int t[1 && 1];
int g[3 > 2];
int h[2 >= 2];
int i[!0];
int k[1 || 0];
int main(void) {
  printf("%zu %zu %zu %zu %zu\n",
         sizeof t / sizeof *t, sizeof g / sizeof *g, sizeof h / sizeof *h,
         sizeof i / sizeof *i, sizeof k / sizeof *k);
  return 0;
}
