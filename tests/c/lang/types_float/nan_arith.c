// FEATURES: lang.type.nan-inf
// MODE: run
// NaN propagates through arithmetic
#include <stdio.h>

int main(void) {
  double nan = __builtin_nan("");
  double x = nan + 1.0;
  printf("%d\n", x != x);
  double y = nan * 2.0;
  printf("%d\n", y != y);
  double z = 0.0 * nan;
  printf("%d\n", z != z);
  double w = nan / 1.0;
  printf("%d\n", w != w);
  double v = 1.0 - nan;
  printf("%d\n", v != v);
  /* NaN in conditions is false */
  printf("%d\n", nan ? 1 : 0);
  printf("%d\n", !nan);
  /* NaN survives compound assignment */
  double a = 1.0;
  a += nan;
  printf("%d\n", a != a);
  return 0;
}
