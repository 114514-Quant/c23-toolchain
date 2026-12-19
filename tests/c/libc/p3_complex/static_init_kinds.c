// FEATURES: lang.init.scalar lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
static float _Complex f = 1.5f + 2.5f * I;
static long double _Complex l = 0.5L + 0.25L * I;
static double _Complex z = 0.0;
int main(void) {
  printf("%.1f %.1f\n", (double)crealf(f), (double)cimagf(f));
  printf("%.2f %.2f\n", (double)creall(l), (double)cimagl(l));
  printf("%.1f %.1f\n", creal(z), cimag(z));
  return 0;
}
