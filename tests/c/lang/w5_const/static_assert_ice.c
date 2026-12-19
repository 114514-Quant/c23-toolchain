// FEATURES: lang.diag.static-assert lang.expr.const-expr
// _Static_assert requires integer constant expressions
#include <stdio.h>
#define SQ(x) ((x) * (x))
int main(void) {
  _Static_assert(1 + 1 == 2, "add");
  _Static_assert(SQ(3) == 9, "macro");
  _Static_assert(sizeof(int) == 4, "size");
  _Static_assert('A' == 65, "char");
  _Static_assert((1 << 4) == 16, "shift");
  _Static_assert(-3 / 2 == -1, "div");
  _Static_assert((2 + 3 > 4) && (1 || 0), "logic");
  _Static_assert((int)2.5 == 2, "cast");
  printf("ok\n");
  return 0;
}
