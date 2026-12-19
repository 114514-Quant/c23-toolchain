// FEATURES: lang.expr.const-expr
// Logical, relational and equality operators in integer constant expressions
#include <stdio.h>
int t[1 && 1];
int f[1 && 0];
int g[3 > 2];
int h[2 == 3];
int i[!0];
int main(void) {
  _Static_assert((1 && 1) == 1, "and");
  _Static_assert((1 || 0) == 1, "or");
  _Static_assert(!0 == 1, "not");
  _Static_assert(!5 == 0, "not5");
  _Static_assert((3 > 2) == 1, "gt");
  _Static_assert((2 >= 3) == 0, "ge");
  _Static_assert((4 != 4) == 0, "ne");
  _Static_assert((1 || 0) && (0 || 1), "mix");
  printf("%zu %zu %zu %zu %zu\n",
         sizeof t / sizeof *t, sizeof f / sizeof *f, sizeof g / sizeof *g,
         sizeof h / sizeof *h, sizeof i / sizeof *i);
  return 0;
}
