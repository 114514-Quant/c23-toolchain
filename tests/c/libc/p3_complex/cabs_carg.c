// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex z = CMPLX(3.0, 4.0);
  printf("%.1f\n", cabs(z));
  printf("%.4f\n", carg(z));
  printf("%.1f\n", cabsf(CMPLXF(3.0f, 4.0f)));
  printf("%.1Lf\n", cabsl(CMPLXL(3.0L, 4.0L)));
  return 0;
}
