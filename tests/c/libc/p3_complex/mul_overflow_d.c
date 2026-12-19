// FEATURES: lang.type.float-arith
// ORACLE: any
#include <complex.h>
#include <math.h>
#include <stdio.h>
int main(void) {
  double _Complex a = CMPLX(1e300, 2e300), b = CMPLX(3e300, 1e300);
  double _Complex m = a * b;   /* __muldc3: overflow -> NaN + inf*i */
  printf("%d %d\n", isinf(creal(m)), isinf(cimag(m)));
  return 0;
}
