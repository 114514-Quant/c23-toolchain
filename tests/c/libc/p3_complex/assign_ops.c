// FEATURES: lang.expr.arith lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a = CMPLX(1.0, 2.0);
  a += CMPLX(0.5, 0.5);
  printf("%.1f %.1f\n", creal(a), cimag(a));
  a *= CMPLX(0.0, 1.0);   /* multiply by i */
  printf("%.1f %.1f\n", creal(a), cimag(a));
  a -= CMPLX(0.0, 0.5);
  printf("%.1f %.1f\n", creal(a), cimag(a));
  a /= CMPLX(2.5, 0.0);
  printf("%.1f %.1f\n", creal(a), cimag(a));
  return 0;
}
