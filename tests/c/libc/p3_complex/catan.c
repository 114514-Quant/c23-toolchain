// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a = catan(CMPLX(1.0, 0.0));
  printf("%.4f %.4f\n", creal(a), cimag(a));
  double _Complex b = catan(CMPLX(2.0, 0.0));   /* atan(2) */
  printf("%.4f %.4f\n", creal(b), cimag(b));
  return 0;
}
