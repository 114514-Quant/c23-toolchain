// FEATURES: lang.func.float-args lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
static double re_sum(double _Complex a, double _Complex b, double _Complex c) {
  return creal(a) + creal(b) + creal(c);
}
int main(void) {
  double r = re_sum(CMPLX(1.0, 9.0), CMPLX(2.0, 8.0), CMPLX(3.0, 7.0));
  printf("%.1f\n", r);
  return 0;
}
