// FEATURES: lang.expr.arith lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a = CMPLX(1.0, 2.0);
  double _Complex n = -a;
  printf("%.1f %.1f\n", creal(n), cimag(n));
  double _Complex p = +a;
  printf("%.1f %.1f\n", creal(p), cimag(p));
  return 0;
}
