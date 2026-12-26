// FEATURES: lang.opt.o2 lang.type.double-arith lang.expr.relational
// ORACLE: any
#include <stdio.h>
#include <math.h>
/* rows of float comparisons: -O2 must keep NaN/inf ordering. */
int main(void) {
  volatile double q = 0.0;
  double inf = 1.0 / q, n = inf - inf;
  int r = 0;
  r += isgreater(2.0, 1.0);
  r += isgreaterequal(1.0, 1.0);
  r += (n < 0.0) || (n > 0.0) ? 0 : 1;   /* NaN: neither */
  r += isnan(n);
  r += isinf(inf);
  r += (int)(3.9) + (int)(-3.9);         /* 3 + -3 = 0 */
  printf("%d\n", r);
  return 0;
}
