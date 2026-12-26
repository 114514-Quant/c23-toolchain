// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  long double _Complex a = CMPLXL(1.5L, 2.5L), b = CMPLXL(-0.5L, 1.0L);
  long double _Complex c = a + b;
  printf("%.2f %.2f\n", (double)creall(c), (double)cimagl(c));
  return 0;
}
