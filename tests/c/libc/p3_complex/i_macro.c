// FEATURES: lang.decl.complex-declarator lang.init.scalar
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a = 3.0 * I;
  printf("%.1f %.1f\n", creal(a), cimag(a));
  double _Complex b = _Complex_I;
  printf("%.1f %.1f\n", creal(b), cimag(b));
  double _Complex c = 1.0 + 2.0 * _Complex_I;
  printf("%.1f %.1f\n", creal(c), cimag(c));
  return 0;
}
