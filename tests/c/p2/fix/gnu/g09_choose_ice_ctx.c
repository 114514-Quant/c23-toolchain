// g09: __builtin_choose_expr with constant branches is itself an integer constant
// expression, usable in _Static_assert, array sizes and case labels; the unselected
// branch (even a string literal) does not make the result non-constant.
// FEATURES: lang.gnu.builtins lang.expr.const-expr lang.decl.static-assert
// MODE: run
#include <stdio.h>
_Static_assert(__builtin_choose_expr(1, 1, "x") == 1, "choose ice");
int buf[__builtin_choose_expr(0, 1, 7)];
int main(void) {
  switch (3) {
  case __builtin_choose_expr(0, 'a', 3):
    printf("case ok\n");
    break;
  }
  printf("%zu\n", sizeof buf / sizeof buf[0]);
  return 0;
}
