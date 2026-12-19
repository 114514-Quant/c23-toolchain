// FEATURES: lang.init.scalar lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
static double _Complex a = 1.0 + 2.0 * I;
static double _Complex b = CMPLX(3.0, -4.0);
int main(void) {
  printf("%.1f %.1f\n", creal(a), cimag(a));
  printf("%.1f %.1f\n", creal(b), cimag(b));
  return 0;
}
