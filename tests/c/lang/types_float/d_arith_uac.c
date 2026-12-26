// FEATURES: lang.type.double-arith lang.type.uac
// MODE: run
// usual arithmetic conversions involving double and long double
#include <stdio.h>

int main(void) {
  printf("%zu\n", sizeof(1.5 + 2));
  printf("%zu\n", sizeof(1.5 + 2.0L));
  printf("%zu\n", sizeof(1.5f + 2.0));
  printf("%zu\n", sizeof(2 + 1.5));
  printf("%zu\n", sizeof(1.5 / 2));
  printf("%d\n", (int)_Generic(1.5 + 2, float: 1, double: 2, long double: 3, default: 0));
  printf("%d\n", (int)_Generic(1.5 + 2.0L, float: 1, double: 2, long double: 3, default: 0));
  printf("%d\n", (int)_Generic(2, float: 1, double: 2, int: 3, default: 0));
  printf("%d\n", (int)(1.5 + 2 == 3.5));
  printf("%d\n", (int)(1.5 + 2.0L == 3.5L));
  printf("%d\n", (int)(7 / 2.0 == 3.5));
  printf("%d\n", (int)(7 / 2 == 3));
  printf("%d\n", (int)(1u + 0.5 == 1.5));
  printf("%d\n", (int)(3L * 1.5 == 4.5));
  return 0;
}
