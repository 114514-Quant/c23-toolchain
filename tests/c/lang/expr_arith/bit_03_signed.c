// FEATURES: lang.expr.bitwise
// ORACLE: bitwise on signed non-negative values; two's complement patterns
#include <stdio.h>
int main(void) {
  int a = 12, b = 10;
  printf("%d\n", a & b);
  printf("%d\n", a | b);
  printf("%d\n", a ^ b);
  printf("%d\n", 0 & 5);
  printf("%d\n", -1 & 255);
  printf("%d\n", -2 & 255);
  return 0;
}
