// g05: __builtin_choose_expr keeps the value category of the selected operand: the
// result is an lvalue when the selected branch is one, so it can be assigned to and
// its address can be taken.  c23cc's old lowering to a conditional expression applied
// lvalue conversion, making the builtin an rvalue ("assignment of read-only ...",
// "lvalue required as unary '&' operand").
// FEATURES: lang.gnu.builtins lang.expr.conditional
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 1, y = 2;
  __builtin_choose_expr(1, x, y) = 3;   /* assigns to x */
  __builtin_choose_expr(0, x, y) = 4;   /* assigns to y */
  int *p = &__builtin_choose_expr(1, x, y);
  printf("%d %d %d\n", x, y, *p);
  return 0;
}
