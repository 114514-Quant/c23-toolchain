// FEATURES: lang.type.float-arith
// MODE: run
// float expressions mixing integers and doubles
#include <stdio.h>

int main(void) {
  float f = 1.5f;
  double d = 2.25;
  printf("%d\n", (int)(f * 2 == 3.0));
  printf("%d\n", (int)(f + d == 3.75));
  printf("%d\n", (int)(d / f == 1.5));
  printf("%d\n", (int)(f - 1 == 0.5f));
  printf("%d\n", (int)(3 * f == 4.5f));
  printf("%d\n", (int)(f / 3 == 0.5f));
  printf("%d\n", (int)(d * 4 == 9.0));
  printf("%d\n", (int)(d - 0.25 == 2.0));
  printf("%d\n", (int)(f * f == 2.25f));
  printf("%d\n", (int)(d * d == 5.0625));
  printf("%d\n", (int)(f + f + f == 4.5f));
  printf("%d\n", (int)(d + d - d == 2.25));
  int i = (int)3.99f;
  printf("%d\n", i);
  double e = 1 / 4.0;
  printf("%d\n", (int)(e == 0.25));
  double g = 3 / 4.0f;
  printf("%d\n", (int)(g == 0.75));
  return 0;
}
