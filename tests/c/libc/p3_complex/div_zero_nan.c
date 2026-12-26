// FEATURES: lang.type.float-arith lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <math.h>
#include <stdio.h>
int main(void) {
  double _Complex a = CMPLX(1.0, 2.0);
  double _Complex z = CMPLX(0.0, 0.0);
  double _Complex w = a / z;
  printf("%d %d\n", isinf(creal(w)) || isnan(creal(w)),
         isinf(cimag(w)) || isnan(cimag(w)));
  double _Complex d = a / CMPLX(2.0, 0.0);
  printf("%.1f %.1f\n", creal(d), cimag(d));
  return 0;
}
