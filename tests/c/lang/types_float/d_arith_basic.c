// FEATURES: lang.type.double-arith
// MODE: run
// basic double arithmetic
#include <stdio.h>

int main(void) {
  double a = 2.5, b = 0.5;
  printf("%d\n", (int)(a + b == 3.0));
  printf("%d\n", (int)(a - b == 2.0));
  printf("%d\n", (int)(a * b == 1.25));
  printf("%d\n", (int)(a / b == 5.0));
  printf("%d\n", (int)(1.0 / 4.0 == 0.25));
  printf("%d\n", (int)(-a == -2.5));
  printf("%d\n", (int)(a + -b == 2.0));
  printf("%d\n", (int)(10.0 / 4.0 == 2.5));
  printf("%d\n", (int)(0.5 * 0.5 == 0.25));
  double c = 10.0;
  c += 2.5;
  printf("%d\n", (int)(c == 12.5));
  c -= 0.5;
  printf("%d\n", (int)(c == 12.0));
  c *= 2.0;
  printf("%d\n", (int)(c == 24.0));
  c /= 8.0;
  printf("%d\n", (int)(c == 3.0));
  return 0;
}
