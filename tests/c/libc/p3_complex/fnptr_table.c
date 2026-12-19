// FEATURES: lang.decl.func-ptr lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
double _Complex add1(double _Complex z) { return z + CMPLX(1.0, 0.0); }
double _Complex neg1(double _Complex z) { return -z; }
int main(void) {
  double _Complex (*ops[2])(double _Complex) = { add1, neg1 };
  double _Complex z = CMPLX(2.0, 3.0);
  for (int i = 0; i < 2; i++) {
    double _Complex r = ops[i](z);
    printf("%.1f %.1f\n", creal(r), cimag(r));
  }
  return 0;
}
