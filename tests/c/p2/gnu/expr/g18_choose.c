// g18: __builtin_choose_expr selects exactly one branch at compile time
// FEATURES: lang.gnu.builtins
#include <stdio.h>
int main(void) {
  int r1 = __builtin_choose_expr(1, 10, 20);
  int r2 = __builtin_choose_expr(0, 10, 20);
  printf("%d %d\n", r1, r2);
  /* the unselected branch is not evaluated: 1/0 would trap */
  int r3 = __builtin_choose_expr(1, 5, 1 / 0);
  printf("%d\n", r3);
  return 0;
}
