// FEATURES: lang.expr.arith lang.init.scalar
// ORACLE: any
#include <complex.h>
#include <stdio.h>
int main(void) {
  double _Complex z = CMPLX(-0.0, 1.0);
  printf("%.1f %.1f\n", creal(z), cimag(z));
  double _Complex w = -z;
  printf("%.1f %.1f\n", creal(w), cimag(w));
  return 0;
}
