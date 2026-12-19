// FEATURES: lang.decl.pointer-declarator lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
int main(void) {
  double _Complex z = CMPLX(5.0, 6.0);
  double _Complex *p = &z;
  **&p = CMPLX(7.0, 8.0);      /* double deref through address-of */
  printf("%.1f %.1f\n", creal(z), cimag(z));
  return 0;
}
