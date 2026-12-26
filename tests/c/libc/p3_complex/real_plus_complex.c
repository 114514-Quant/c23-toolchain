// FEATURES: lang.type.float-arith lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex c = 1.0 + I;
  printf("%.1f %.1f\n", creal(c), cimag(c));
  double _Complex d = 2.5 + 2.0 * I;
  printf("%.1f %.1f\n", creal(d), cimag(d));
  return 0;
}
