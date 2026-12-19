// FEATURES: libc.tgmath.exp lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <tgmath.h>
#include <complex.h>
int main(void) {
  double _Complex e = exp(I * 3.14159265358979);
  printf("%.4f %.4f\n", creal(e), cimag(e));
  double _Complex p = pow(CMPLX(1.0, 1.0), CMPLX(4.0, 0.0));
  printf("%.4f %.4f\n", creal(p), cimag(p));
  return 0;
}
