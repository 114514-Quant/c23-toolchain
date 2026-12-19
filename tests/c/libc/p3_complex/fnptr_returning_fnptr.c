// FEATURES: lang.func.float-args lang.decl.func-ptr
// ORACLE: any
#include <complex.h>
#include <stdio.h>
static double _Complex (*pick(int which))(double _Complex) {
  static double _Complex (*table[2])(double _Complex);
  table[0] = conj;
  table[1] = cproj;
  return table[which];
}
int main(void) {
  double _Complex z = CMPLX(1.0, 2.0);
  double _Complex r = pick(0)(z);
  printf("%.1f %.1f\n", creal(r), cimag(r));
  return 0;
}
