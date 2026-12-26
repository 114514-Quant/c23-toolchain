// g19: __builtin_choose_expr with pointers and sizeof-style selection
// FEATURES: lang.gnu.builtins
#include <stdio.h>
int main(void) {
  int x = 7;
  int *p = __builtin_choose_expr(1, &x, (int *)0);
  printf("%d\n", *p);
  /* constant 0 selects the else branch: a null pointer */
  int *q = __builtin_choose_expr(0, &x, (int *)0);
  printf("%d\n", q == (int *)0);
  return 0;
}
