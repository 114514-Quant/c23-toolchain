// FEATURES: lang.type.float-arith lang.type.uac
// MODE: run
// usual arithmetic conversions involving float
#include <stdio.h>

int main(void) {
  printf("%zu\n", sizeof(1.5f + 2));
  printf("%zu\n", sizeof(1.5f + 2.0));
  printf("%zu\n", sizeof(1.5f + 2.0L));
  printf("%zu\n", sizeof(1.5f * 2.0f));
  printf("%zu\n", sizeof(2 + 1.5));
  printf("%zu\n", sizeof(1.5f / 2));
  printf("%d\n", (int)_Generic(1.5f + 2, float: 1, double: 2, long double: 3, default: 0));
  printf("%d\n", (int)_Generic(1.5f + 2.0, float: 1, double: 2, long double: 3, default: 0));
  printf("%d\n", (int)_Generic(1.5f + 2.0L, float: 1, double: 2, long double: 3, default: 0));
  printf("%d\n", (int)_Generic(1.5f, float: 1, double: 2, default: 0));
  printf("%d\n", (int)(1.5f + 2 == 3.5f));
  printf("%d\n", (int)(1.5f + 2.0 == 3.5));
  printf("%d\n", (int)(3 == 3.0f));
  printf("%d\n", (int)(7 / 2.0f == 3.5f));
  printf("%d\n", (int)(1.5f * 4 == 6.0f));
  return 0;
}
