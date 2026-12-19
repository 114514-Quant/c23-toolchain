// g06: the unselected branch of __builtin_choose_expr is not evaluated: side effects
// in it never happen (GCC discards the dead branch before code generation).
// FEATURES: lang.gnu.builtins lang.expr.conditional
// MODE: run
#include <stdio.h>
int calls = 0;
int f(void) { ++calls; return 10; }
int g(void) { ++calls; return 20; }
int main(void) {
  int r = __builtin_choose_expr(1, f(), g());
  printf("%d %d\n", r, calls);
  calls = 0;
  r = __builtin_choose_expr(0, f(), g());
  printf("%d %d\n", r, calls);
  return 0;
}
