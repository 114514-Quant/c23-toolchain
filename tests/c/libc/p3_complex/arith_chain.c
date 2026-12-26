// FEATURES: lang.expr.arith lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex z = CMPLX(0.0, 1.0);
  double _Complex w = z * z;          /* -1 */
  w = w + z;                          /* -1 + i */
  w = w * CMPLX(2.0, 0.0);            /* -2 + 2i */
  w = w / CMPLX(0.0, 2.0);            /* (-2+2i)/2i = 1 + i */
  printf("%.1f %.1f\n", creal(w), cimag(w));
  return 0;
}
