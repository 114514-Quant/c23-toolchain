// FEATURES: lang.expr.equality lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a = CMPLX(1.0, 2.0), b = CMPLX(1.0, 2.0), c = CMPLX(1.0, 3.0);
  printf("%d %d %d %d\n", a == b, a == c, a != c, a != b);
  return 0;
}
