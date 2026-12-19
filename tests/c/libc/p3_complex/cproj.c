// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex z = CMPLX(2.0, 3.0);
  double _Complex p = cproj(z);
  printf("%.1f %.1f\n", creal(p), cimag(p));
  double _Complex inf = CMPLX(1.0/0.0, 2.0);
  double _Complex q = cproj(inf);
  printf("%.1f %.1f\n", creal(q), cimag(q));
  return 0;
}
