// FEATURES: libc.tgmath.sqrt lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <tgmath.h>
#include <complex.h>
int main(void) {
  double _Complex z = 2.0 * I;
  double _Complex r = sqrt(z);   /* csqrt(2i) = 1 + i */
  printf("%.4f %.4f\n", creal(r), cimag(r));
  double d = sqrt(4.0);          /* real dispatch still works */
  printf("%.1f\n", d);
  return 0;
}
