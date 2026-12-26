// FEATURES: lang.expr.equality lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a = CMPLX(1.0, 2.0);
  double _Complex z = CMPLX(0.0, 0.0);
  printf("%d %d %d %d\n", a == 1.0, a != 1.0, z == 0.0, 0.0 == z);
  return 0;
}
