// FEATURES: lang.gnu.builtins
// MODE: run
#include <stdio.h>
int main(void) {
  volatile int v = 3;
  int var = 4;
  printf("%d\n", __builtin_constant_p(5));
  printf("%d\n", __builtin_constant_p(5 + 6));
  printf("%d\n", __builtin_constant_p(v));
  printf("%d\n", __builtin_constant_p(var));
  printf("%d\n", __builtin_constant_p("str"));
  return 0;
}
