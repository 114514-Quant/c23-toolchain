// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  long double _Complex a = CMPLXL(1.0L, 1.0L), b = CMPLXL(1.0L, 1.0L);
  long double _Complex c = a * b;   /* 2i */
  printf("%.1f %.1f\n", (double)creall(c), (double)cimagl(c));
  return 0;
}
