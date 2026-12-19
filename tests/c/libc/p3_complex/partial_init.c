// FEATURES: lang.init.scalar lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
int main(void) {
  double _Complex z = {2.5};   /* imag defaults to 0 */
  printf("%.1f %.1f\n", creal(z), cimag(z));
  return 0;
}
