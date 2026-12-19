// FEATURES: lang.expr.arith lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
int main(void) {
  double _Complex z = CMPLX(1.0, 1.0);
  double _Complex w = (z += CMPLX(1.0, 0.0), z * CMPLX(2.0, 0.0));
  printf("%.1f %.1f\n", creal(w), cimag(w));
  printf("%.1f %.1f\n", creal(z), cimag(z));
  return 0;
}
