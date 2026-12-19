// FEATURES: lang.init.designated lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
int main(void) {
  double _Complex a[4] = { [2] = CMPLX(1.0, 1.0) };
  for (int i = 0; i < 4; i++)
    printf("%.0f %.0f\n", creal(a[i]), cimag(a[i]));
  return 0;
}
