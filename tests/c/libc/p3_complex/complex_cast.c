// FEATURES: lang.type.float-conv lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  int x = 5;
  double _Complex c = (double _Complex)x;
  printf("%.1f %.1f\n", creal(c), cimag(c));
  double _Complex d = CMPLX(1.0, 2.0);
  float _Complex f = (float _Complex)d;
  printf("%.1f %.1f\n", (double)crealf(f), (double)cimagf(f));
  return 0;
}
