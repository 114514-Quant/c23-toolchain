// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a = CMPLX(1.0, 2.0), b = CMPLX(3.5, -1.0);
  double _Complex c = a + b;
  printf("%.2f %.2f\n", creal(c), cimag(c));
  return 0;
}
