// FEATURES: lang.decl.complex-declarator lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
int main(void) {
  double _Complex z = CMPLX(1.0, 2.0);
  printf("%.1f\n", creal(z));
  return 0;
}
