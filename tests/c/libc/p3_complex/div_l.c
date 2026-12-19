// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  long double _Complex a = CMPLXL(2.0L, 4.0L), b = CMPLXL(2.0L, 0.0L);
  long double _Complex c = a / b;
  printf("%.1f %.1f\n", (double)creall(c), (double)cimagl(c));
  return 0;
}
