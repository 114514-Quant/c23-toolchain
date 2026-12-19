// FEATURES: lang.expr.arith
// ORACLE: operator precedence and associativity
#include <stdio.h>
int main(void) {
  printf("%d\n", 2 + 3 * 4);
  printf("%d\n", (2 + 3) * 4);
  printf("%d\n", 20 / 2 * 5);
  printf("%d\n", 20 / (2 * 5));
  printf("%d\n", 10 - 3 - 4);
  printf("%d\n", 100 / 10 / 2);
  printf("%d\n", 7 + 8 % 3);
  printf("%d\n", -2 * 3 + 4);
  return 0;
}
