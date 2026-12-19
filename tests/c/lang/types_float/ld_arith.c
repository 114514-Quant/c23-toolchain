// FEATURES: lang.type.long-double
// MODE: run
// long double arithmetic
#include <stdio.h>

int main(void) {
  long double a = 2.5L, b = 0.5L;
  printf("%d\n", (int)(a + b == 3.0L));
  printf("%d\n", (int)(a - b == 2.0L));
  printf("%d\n", (int)(a * b == 1.25L));
  printf("%d\n", (int)(a / b == 5.0L));
  printf("%d\n", (int)(1.0L / 4.0L == 0.25L));
  printf("%d\n", (int)(-a == -2.5L));
  printf("%d\n", (int)(10.0L / 4.0L == 2.5L));
  long double c = 10.0L;
  c += 2.5L;
  printf("%d\n", (int)(c == 12.5L));
  c -= 0.5L;
  printf("%d\n", (int)(c == 12.0L));
  c *= 2.0L;
  printf("%d\n", (int)(c == 24.0L));
  c /= 8.0L;
  printf("%d\n", (int)(c == 3.0L));
  printf("%d\n", (int)(1.0L / 3.0L * 3.0L == 1.0L));
  printf("%d\n", (int)(0.5L + 0.25L == 0.75L));
  printf("%d\n", (int)(1.5L + 1 == 2.5L));
  printf("%d\n", (int)(3 * 1.5L == 4.5L));
  return 0;
}
