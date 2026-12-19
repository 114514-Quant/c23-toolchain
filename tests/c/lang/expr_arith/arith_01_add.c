// FEATURES: lang.expr.arith
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 17, b = -5;
  printf("%d\n", a + b);
  printf("%d\n", a - b);
  printf("%d\n", -a + b);
  printf("%d\n", 0 + 0);
  long l = 1000000L;
  printf("%ld\n", l + l);
  return 0;
}
