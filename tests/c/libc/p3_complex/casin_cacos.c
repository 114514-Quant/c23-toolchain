// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a = casin(CMPLX(0.5, 0.0));
  printf("%.4f %.4f\n", creal(a), cimag(a));
  double _Complex b = cacos(CMPLX(0.5, 0.0));
  printf("%.4f %.4f\n", creal(b), cimag(b));
  return 0;
}
