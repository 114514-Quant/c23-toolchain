// FEATURES: lang.decl.storage-static lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
static double _Complex g = CMPLX(1.0, 1.0);
void bump(double k) { g += CMPLX(k, k); }
int main(void) {
  bump(0.5);
  bump(0.25);
  printf("%.2f %.2f\n", creal(g), cimag(g));
  return 0;
}
