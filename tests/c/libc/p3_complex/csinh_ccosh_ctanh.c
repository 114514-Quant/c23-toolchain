// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex s = csinh(CMPLX(1.0, 0.0));
  printf("%.4f %.4f\n", creal(s), cimag(s));
  double _Complex c = ccosh(CMPLX(1.0, 0.0));
  printf("%.4f %.4f\n", creal(c), cimag(c));
  double _Complex t = ctanh(CMPLX(1.0, 0.0));
  printf("%.4f %.4f\n", creal(t), cimag(t));
  return 0;
}
