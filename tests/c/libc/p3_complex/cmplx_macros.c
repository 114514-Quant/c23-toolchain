// FEATURES: lang.decl.complex-declarator lang.init.scalar
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex d = CMPLX(1.5, -2.5);
  float _Complex f = CMPLXF(0.5f, 1.5f);
  long double _Complex l = CMPLXL(2.5L, 3.5L);
  printf("%.1f %.1f\n", creal(d), cimag(d));
  printf("%.1f %.1f\n", (double)crealf(f), (double)cimagf(f));
  printf("%.1f %.1f\n", (double)creall(l), (double)cimagl(l));
  return 0;
}
