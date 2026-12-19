// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  float _Complex a = CMPLXF(1.0f, 2.0f), b = CMPLXF(0.5f, -0.25f);
  float _Complex c = a + b;
  printf("%.3f %.3f\n", (double)crealf(c), (double)cimagf(c));
  return 0;
}
