// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  float _Complex f = cexpf(CMPLXF(0.0f, 1.5707963f));
  printf("%.3f %.3f\n", (double)crealf(f), (double)cimagf(f));
  long double _Complex l = cexpl(CMPLXL(0.0L, 0.0L));
  printf("%.1Lf %.1Lf\n", creall(l), cimagl(l));
  long double _Complex m = clogl(CMPLXL(1.0L, 0.0L));
  printf("%.1Lf %.1Lf\n", creall(m), cimagl(m));
  return 0;
}
