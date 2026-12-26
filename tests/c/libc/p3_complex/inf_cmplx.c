// FEATURES: lang.init.scalar lang.type.float-arith
// ORACLE: any
#include <complex.h>
#include <math.h>
#include <stdio.h>
int main(void) {
  double _Complex a = CMPLX(INFINITY, 0.0);
  double _Complex b = CMPLX(0.0, -INFINITY);
  printf("%d %d\n", isinf(creal(a)) != 0, isinf(cimag(b)) != 0);
  double _Complex p = a * b;   /* via libcall */
  printf("%d\n", isinf(creal(p)) || isnan(creal(p)));
  return 0;
}
