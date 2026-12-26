// FEATURES: lang.expr.arith lang.type.float-arith
// ORACLE: no floating printf; print via integer casts and comparisons
#include <stdio.h>
int main(void) {
  double d = 2.5;
  float f = 1.5f;
  printf("%d\n", (int)(d + f));
  printf("%d\n", (int)(d * f));
  printf("%d\n", (int)(-d));
  printf("%d\n", d > 2.0);
  printf("%d\n", d == 2.5);
  printf("%d\n", f + f == 3.0);
  printf("%d\n", (int)(0.1 + 0.2 == 0.3));
  printf("%d\n", (int)(3.0 / 2.0));
  return 0;
}
