// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex z = CMPLX(1.0, 2.0);
  float _Complex f = CMPLXF(1.0f, 2.0f);
  long double _Complex l = CMPLXL(1.0L, 2.0L);
  printf("%.1f %.1f\n", creal(conj(z)), cimag(conj(z)));
  printf("%.1f %.1f\n", (double)creal(conjf(f)), (double)cimag(conjf(f)));
  printf("%.1f %.1f\n", (double)creal(conjl(l)), (double)cimag(conjl(l)));
  return 0;
}
