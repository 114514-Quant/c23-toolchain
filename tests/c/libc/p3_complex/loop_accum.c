// FEATURES: lang.expr.arith lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
int main(void) {
  double _Complex sum = CMPLX(0.0, 0.0);
  double _Complex step = CMPLX(0.5, 0.25);
  for (int i = 0; i < 4; i++)
    sum += 1.0 * I;
  printf("%.2f %.2f\n", creal(sum), cimag(sum));
  double _Complex prod = CMPLX(1.0, 0.0);
  for (int i = 0; i < 3; i++)
    prod *= CMPLX(0.0, 1.0);   /* i^3 = -i */
  printf("%.1f %.1f\n", creal(prod), cimag(prod));
  return 0;
}
