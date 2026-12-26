// FEATURES: lang.expr.bitwise
// ORACLE: any
/* negative operands: two's complement representation (C23 mandates it) */
#include <limits.h>
#include <stdio.h>
int main(void) {
  printf("%d\n", -8 ^ -3);
  printf("%d\n", -8 | -3);
  printf("%d\n", -8 & -3);
  printf("%d\n", -1 & 0xFF);
  printf("%d\n", -1 ^ INT_MIN == INT_MIN);
  return 0;
}
