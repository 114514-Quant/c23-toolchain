// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a = cpow(CMPLX(1.0, 1.0), CMPLX(4.0, 0.0));   /* -4 */
  printf("%.4f %.4f\n", creal(a), cimag(a));
  double _Complex b = cpow(CMPLX(2.0, 0.0), CMPLX(3.0, 0.0));   /* 8 */
  printf("%.4f %.4f\n", creal(b), cimag(b));
  return 0;
}
