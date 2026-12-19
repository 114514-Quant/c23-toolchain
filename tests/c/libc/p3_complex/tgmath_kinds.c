// FEATURES: libc.tgmath.sin lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <tgmath.h>
#include <complex.h>
int main(void) {
  float _Complex f = CMPLXF(1.0f, 0.0f);
  float _Complex sf = sin(f);    /* csinf(1) */
  printf("%.4f %.4f\n", (double)crealf(sf), (double)cimagf(sf));
  double _Complex d = CMPLX(1.0, 0.0);
  double _Complex sd = sin(d);
  printf("%.4f %.4f\n", creal(sd), cimag(sd));
  return 0;
}
