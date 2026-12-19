// FEATURES: lang.func.float-args lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
static long double _Complex f(long double _Complex a, long double _Complex b,
                              long double _Complex c) {
  return a * b + c;
}
int main(void) {
  long double _Complex r = f(CMPLXL(1.0L, 1.0L), CMPLXL(1.0L, -1.0L),
                             CMPLXL(0.5L, 0.5L));
  printf("%.1f %.1f\n", (double)creall(r), (double)cimagl(r));
  return 0;
}
