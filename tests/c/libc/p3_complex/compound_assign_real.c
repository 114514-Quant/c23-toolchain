// FEATURES: lang.expr.arith lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
int main(void) {
  double _Complex z = CMPLX(2.0, 6.0);
  z *= 2.0;                    /* real compound assign */
  printf("%.1f %.1f\n", creal(z), cimag(z));
  z /= 4.0;
  printf("%.2f %.2f\n", creal(z), cimag(z));
  return 0;
}
