// FEATURES: lang.type.float-conv lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a = CMPLX(1.5, 2.5);
  double r = a;          /* imaginary part discarded */
  printf("%.1f\n", r);
  float f = a;
  printf("%.1f\n", (double)f);
  long double l = a;
  printf("%.1f\n", (double)l);
  return 0;
}
