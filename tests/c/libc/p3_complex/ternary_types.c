// FEATURES: lang.type.float-conv lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
int main(void) {
  double _Complex a = CMPLX(1.0, 2.0);
  double r = 3.0;
  /* conditional between complex and real: common type double _Complex */
  double _Complex c = 1 ? a : r;
  printf("%.1f %.1f\n", creal(c), cimag(c));
  return 0;
}
