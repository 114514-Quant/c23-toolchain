// FEATURES: lang.type.float-arith
// ORACLE: none
// gcc 13 libgcc __divdc3 returns nan for (1e300+1e300i)/(1e-300+1e-300i);
// our division scaling path keeps the quotient finite, so this test is
// checked against our own expected output only.
#include <complex.h>
#include <math.h>
#include <stdio.h>
int main(void) {
  double _Complex a = CMPLX(1e300, 1e300), b = CMPLX(1e-300, 1e-300);
  double _Complex q = a / b;   /* __divdc3 scaling: imag must not be nan */
  printf("%d\n", !isnan(cimag(q)));
  return 0;
}
