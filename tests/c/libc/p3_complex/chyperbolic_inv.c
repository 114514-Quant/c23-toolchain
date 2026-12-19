// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a = casinh(CMPLX(1.0, 0.0));
  printf("%.4f %.4f\n", creal(a), cimag(a));
  double _Complex b = cacosh(CMPLX(2.0, 0.0));
  printf("%.4f %.4f\n", creal(b), cimag(b));
  double _Complex c = catanh(CMPLX(0.5, 0.0));
  printf("%.4f %.4f\n", creal(c), cimag(c));
  return 0;
}
