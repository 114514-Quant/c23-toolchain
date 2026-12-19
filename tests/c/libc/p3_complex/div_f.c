// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  float _Complex a = CMPLXF(1.0f, 0.0f), b = CMPLXF(0.0f, 1.0f);
  float _Complex c = a / b;   /* -i */
  printf("%.1f %.1f\n", (double)crealf(c), (double)cimagf(c));
  return 0;
}
