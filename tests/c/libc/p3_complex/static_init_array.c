// FEATURES: lang.init.array lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
static double _Complex a[3] = {1.0 + I, 2.0 + 2.0 * I, 3.0 + 3.0 * I};
int main(void) {
  for (int i = 0; i < 3; i++)
    printf("%.1f %.1f\n", creal(a[i]), cimag(a[i]));
  return 0;
}
