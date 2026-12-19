// FEATURES: lang.func.many-args lang.expr.call lang.expr.arith
// ORACLE: any
#include <stdio.h>
static int sum7(int a, int b, int c, int d, int e, int f, int g) {
  return a + b * 10 + c * 100 + d * 1000 + e * 10000 + f * 100000 + g * 1000000;
}
int main(void) {
  printf("%d\n", sum7(1, 2, 3, 4, 5, 6, 7));
  printf("%d\n", sum7(9, 8, 7, 6, 5, 4, 3));
  return 0;
}
