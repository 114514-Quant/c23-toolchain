// FEATURES: lang.func.float-args lang.type.long-double lang.expr.call
// ORACLE: any
#include <stdio.h>
static long double ld_scale(long double x, long double k) { return x * k; }
static long double ld_mix(int i, long double x, double d) { return x * i + (long double)d; }
int main(void) {
  long double c = ld_scale(2.5L, 4.0L);
  long double m = ld_mix(3, 2.0L, 0.5);
  printf("%d %d %d\n", (int)c, (int)(c * 10), c == 10.0L);
  printf("%d %d\n", (int)(m * 2), m == 6.5L);
  printf("%d %d\n", (int)sizeof(long double), (int)_Alignof(long double));
  return 0;
}
