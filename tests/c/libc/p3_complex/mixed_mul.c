// FEATURES: lang.type.float-arith lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  float _Complex a = CMPLXF(1.0f, 1.0f);
  double d = 2.5;
  double _Complex c = a * d;
  printf("%.2f %.2f\n", creal(c), cimag(c));
  return 0;
}
