// FEATURES: lang.expr.const-expr lang.expr.div-mod
// Truncating division and remainder in constant expressions (C23 6.6p5)
#include <stdio.h>
int a[7 / 2];
int b[9 % 4];
static int x = -7 / 2;
static int y = -7 % 2;
static int z = 7 / -2;
static int w = 7 % -2;
int main(void) {
  _Static_assert((-7 / 2) == -3, "div");
  _Static_assert((-7 % 2) == -1, "mod");
  _Static_assert((7 / -2) == -3, "div2");
  _Static_assert((7 % -2) == 1, "mod2");
  printf("%d %d %d %d\n", x, y, z, w);
  printf("%zu %zu\n", sizeof a / sizeof *a, sizeof b / sizeof *b);
  return 0;
}
