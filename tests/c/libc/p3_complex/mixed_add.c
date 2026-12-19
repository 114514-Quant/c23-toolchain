// FEATURES: lang.type.float-arith lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a = CMPLX(1.0, 2.0);
  float _Complex b = CMPLXF(0.5f, 0.5f);
  double _Complex c = a + b;   /* usual arithmetic conversions: float -> double */
  printf("%.2f %.2f\n", creal(c), cimag(c));
  return 0;
}
