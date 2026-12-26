// FEATURES: lang.init.zero-fill lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
static double _Complex z;      /* zero initialized */
static double _Complex arr[2]; /* zero filled */
int main(void) {
  printf("%.1f %.1f\n", creal(z), cimag(z));
  printf("%.1f %.1f\n", creal(arr[1]), cimag(arr[1]));
  return 0;
}
