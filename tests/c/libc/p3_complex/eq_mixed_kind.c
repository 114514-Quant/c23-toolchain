// FEATURES: lang.expr.equality lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  float _Complex f = CMPLXF(1.0f, 1.0f);
  double _Complex d = CMPLX(1.0, 1.0);
  printf("%d %d\n", f == d, f != d);
  long double _Complex l = CMPLXL(2.0L, 2.0L);
  printf("%d %d\n", l == d, l != d);
  return 0;
}
