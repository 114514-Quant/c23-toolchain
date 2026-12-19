// FEATURES: lang.expr.const-expr lang.expr.conditional
// The conditional operator in constant expressions
#include <stdio.h>
int a[1 ? 4 : 9];
int b[0 ? 4 : 9];
static int s = 2 > 1 ? 10 : 20;
static int t = 0 ? 10 : 20;
int main(void) {
  _Static_assert((1 ? 3 : 4) == 3, "t1");
  _Static_assert((0 ? 3 : 4) == 4, "t2");
  _Static_assert((2 == 2 ? 1 : 0) == 1, "t3");
  _Static_assert((1 ? 1 ? 5 : 6 : 7) == 5, "nest");
  printf("%zu %zu %d %d\n",
         sizeof a / sizeof *a, sizeof b / sizeof *b, s, t);
  return 0;
}
