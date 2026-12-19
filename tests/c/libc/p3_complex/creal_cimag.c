// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex z = 4.0 - 3.0 * I;
  printf("%.1f %.1f\n", creal(z), cimag(z));
  float _Complex f = 1.5f + 2.5f * I;
  printf("%.1f %.1f\n", (double)crealf(f), (double)cimagf(f));
  long double _Complex l = 7.5L + 8.5L * I;
  printf("%.1f %.1f\n", (double)creall(l), (double)cimagl(l));
  return 0;
}
