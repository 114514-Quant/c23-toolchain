// FEATURES: lang.type.float-arith lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a = CMPLX(1.0, 2.0);
  double _Complex t = 2.0 * a;
  printf("%.1f %.1f\n", creal(t), cimag(t));
  double _Complex u = a / 2.0;
  printf("%.1f %.1f\n", creal(u), cimag(u));
  return 0;
}
