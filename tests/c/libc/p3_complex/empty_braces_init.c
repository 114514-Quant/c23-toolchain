// FEATURES: lang.init.empty-braces lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
int main(void) {
  double _Complex z = {};    /* C23 {} zero init */
  double _Complex w = {0};
  printf("%.1f %.1f %.1f %.1f\n", creal(z), cimag(z), creal(w), cimag(w));
  return 0;
}
