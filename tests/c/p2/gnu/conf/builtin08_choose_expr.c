// FEATURES: lang.gnu.builtins
// MODE: run
#include <stdio.h>
int main(void) {
  int se = 0;
  int r = __builtin_choose_expr(1, (se = 5, 10), (se = 99, 20));
  printf("%d %d\n", r, se);
  se = 0;
  r = __builtin_choose_expr(0, (se = 5, 10), (se = 99, 20));
  printf("%d %d\n", r, se);
  printf("%d\n", __builtin_choose_expr(1, 1, "x"));
  return 0;
}
