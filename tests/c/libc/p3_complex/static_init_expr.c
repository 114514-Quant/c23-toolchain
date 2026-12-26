// FEATURES: lang.init.scalar lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
static double _Complex p = (1.0 + 2.0 * I) * (3.0 + 4.0 * I);  /* -5 + 10i */
static double _Complex q = (1.0 + 2.0 * I) / (1.0 + 1.0 * I);  /* 1.5 + 0.5i */
static double _Complex r = -(0.5 + 0.25 * I);
int main(void) {
  printf("%.1f %.1f\n", creal(p), cimag(p));
  printf("%.1f %.1f\n", creal(q), cimag(q));
  printf("%.2f %.2f\n", creal(r), cimag(r));
  return 0;
}
