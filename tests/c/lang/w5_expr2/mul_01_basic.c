// FEATURES: lang.expr.arith
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d\n", 6 * 7);
  printf("%d\n", -6 * 7);
  printf("%d\n", -6 * -7);
  printf("%d\n", 12 / 4);
  printf("%d\n", 13 / 4);
  printf("%d\n", 13 % 4);
  printf("%d\n", 0 * 5);
  printf("%d\n", 0 / 5);
  printf("%d\n", 0 % 5);
  printf("%d\n", 100 * 0 + 5);
  return 0;
}
