// FEATURES: lang.type.long-double
// MODE: run
// long double comparisons and mixed-type ordering
#include <stdio.h>

int main(void) {
  long double a = 1.5L, b = 2.5L;
  printf("%d\n", (int)(a < b));
  printf("%d\n", (int)(a > b));
  printf("%d\n", (int)(a <= 1.5L));
  printf("%d\n", (int)(a >= 1.5L));
  printf("%d\n", (int)(a == 1.5L));
  printf("%d\n", (int)(a != b));
  printf("%d\n", (int)(1 < 1.5L));
  printf("%d\n", (int)(2 > 1.5L));
  printf("%d\n", (int)(-1 == -1.0L));
  printf("%d\n", (int)(0.5L == 0.5f));
  printf("%d\n", (int)(0.1L < 0.1));
  printf("%d\n", (int)(0.3L > 0.3));
  return 0;
}
