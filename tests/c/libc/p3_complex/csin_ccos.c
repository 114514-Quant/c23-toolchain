// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex s = csin(CMPLX(1.0, 0.0));
  printf("%.4f %.4f\n", creal(s), cimag(s));
  double _Complex c = ccos(CMPLX(1.0, 0.0));
  printf("%.4f %.4f\n", creal(c), cimag(c));
  double _Complex t = ctan(CMPLX(0.0, 1.0));   /* tanh(i) = i tan(1) */
  printf("%.4f %.4f\n", creal(t), cimag(t));
  return 0;
}
