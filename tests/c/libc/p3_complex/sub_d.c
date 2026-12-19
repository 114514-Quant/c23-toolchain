// FEATURES: lang.decl.complex-declarator lang.expr.arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a = CMPLX(1.0, 2.0), b = CMPLX(3.0, -1.0);
  double _Complex c = a - b;
  printf("%.1f %.1f\n", creal(c), cimag(c));
  return 0;
}
