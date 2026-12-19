// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  float _Complex a = CMPLXF(1.0f, 2.0f), b = CMPLXF(3.0f, -4.0f);
  float _Complex c = a * b;
  printf("%.1f %.1f\n", (double)crealf(c), (double)cimagf(c));
  return 0;
}
