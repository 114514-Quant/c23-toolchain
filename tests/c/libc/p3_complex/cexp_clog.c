// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex e = cexp(I * 3.141592653589793);
  printf("%.4f %.4f\n", creal(e), cimag(e));
  double _Complex l = clog(CMPLX(2.718281828459045, 0.0));
  printf("%.4f %.4f\n", creal(l), cimag(l));
  double _Complex p = cexp(CMPLX(0.0, 1.5707963267948966));  /* e^{i pi/2} = i */
  printf("%.4f %.4f\n", creal(p), cimag(p));
  return 0;
}
