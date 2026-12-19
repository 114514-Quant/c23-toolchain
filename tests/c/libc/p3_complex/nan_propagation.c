// FEATURES: lang.type.float-arith
// ORACLE: any
#include <complex.h>
#include <math.h>
#include <stdio.h>
int main(void) {
  double _Complex a = CMPLX(0.0/0.0, 1.0);
  double _Complex b = CMPLX(1.0, 1.0);
  double _Complex m = a * b;
  printf("%d\n", isnan(creal(m)));
  double _Complex s = a + b;
  printf("%d\n", isnan(creal(s)));
  return 0;
}
