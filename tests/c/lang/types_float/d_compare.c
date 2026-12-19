// FEATURES: lang.type.double-arith
// MODE: run
// double comparisons
#include <stdio.h>

int main(void) {
  double a = 1.5, b = 2.5;
  printf("%d\n", (int)(a < b));
  printf("%d\n", (int)(a > b));
  printf("%d\n", (int)(a <= 1.5));
  printf("%d\n", (int)(a >= 1.5));
  printf("%d\n", (int)(a == 1.5));
  printf("%d\n", (int)(a != b));
  printf("%d\n", (int)(1 < 1.5));
  printf("%d\n", (int)(2 > 1.5));
  printf("%d\n", (int)(-1 == -1.0));
  printf("%d\n", (int)(0.0 == -0.0));
  printf("%d\n", (int)(0.0 < -0.0));
  printf("%d\n", (int)(0.5 == 0.5f));
  printf("%d\n", (int)(16777217.0 > 16777216.0));
  printf("%d\n", (int)(0.1 < 0.1000000000000001));
  printf("%d\n", (int)(0.1 > 0.0999999999999999));
  printf("%d\n", (int)(1e308 > 1e307));
  return 0;
}
