// FEATURES: lang.expr.equality lang.type.float-arith
// ORACLE: any
#include <complex.h>
#include <math.h>
#include <stdio.h>
int main(void) {
  double _Complex a = CMPLX(0.0/0.0, 1.0);
  double _Complex b = CMPLX(1.0, 1.0);
  printf("%d %d\n", a == b, a != b);
  double _Complex c = CMPLX(1.0, 0.0/0.0);
  printf("%d %d\n", c == c, c != c);
  return 0;
}
