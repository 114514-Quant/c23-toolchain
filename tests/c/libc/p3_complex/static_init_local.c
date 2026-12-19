// FEATURES: lang.init.scalar lang.decl.static-local
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  static double _Complex s = (2.0 + 1.0 * I) * I;   /* -1 + 2i */
  printf("%.1f %.1f\n", creal(s), cimag(s));
  return 0;
}
