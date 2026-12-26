// FEATURES: lang.func.float-args lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
int main(void) {
  double _Complex z = cexp(clog(CMPLX(3.0, 4.0)));   /* back to 3+4i */
  printf("%.1f %.1f\n", creal(z), cimag(z));
  double m = cabs(cexp(CMPLX(0.0, 2.0)));            /* |e^{2i}| = 1 */
  printf("%.1f\n", m);
  return 0;
}
