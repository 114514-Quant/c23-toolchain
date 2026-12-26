// FEATURES: lang.type.float-arith lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a = CMPLX(1.0, 2.0);
  double _Complex c = a + 10.0;
  printf("%.1f %.1f\n", creal(c), cimag(c));
  double _Complex f = a - 0.5;
  printf("%.1f %.1f\n", creal(f), cimag(f));
  return 0;
}
