// FEATURES: lang.gnu.builtins lang.expr.const-expr
// __builtin_constant_p folds to 0/1
#include <stdio.h>
int main(void) {
  printf("%d %d\n", __builtin_constant_p(1 + 2), __builtin_constant_p(7 * 8));
  volatile int v = 3;
  printf("%d\n", __builtin_constant_p(v));
  int arr[__builtin_constant_p(1) ? 4 : 8];
  printf("%zu\n", sizeof arr / sizeof arr[0]);
  printf("%d\n", __builtin_constant_p("text"));
  return 0;
}
