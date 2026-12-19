// FEATURES: lang.func.prototype-conv
// MODE: run
// ORACLE: any
// 6.5.2.2: arguments convert to the parameter types via the prototype
#include <stdio.h>
static int sum2(int a, int b) { return a + b; }
static double dsum(double a, double b) { return a + b; }
static char trunc8(char c) { return c; }
int main(void) {
  printf("%d\n", sum2('A', 1));
  printf("%d\n", (int)dsum(1, 2));
  printf("%d\n", trunc8(321));
  printf("%c\n", trunc8(321));
  printf("%d\n", sum2(2.9, 3.9));
  return 0;
}
