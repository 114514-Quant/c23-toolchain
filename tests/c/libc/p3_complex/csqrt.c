// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a = csqrt(CMPLX(-4.0, 0.0));   /* 2i */
  printf("%.4f %.4f\n", creal(a), cimag(a));
  double _Complex b = csqrt(CMPLX(3.0, 4.0));    /* 2+i */
  printf("%.4f %.4f\n", creal(b), cimag(b));
  float _Complex c = csqrtf(CMPLXF(-1.0f, 0.0f));
  printf("%.4f %.4f\n", (double)crealf(c), (double)cimagf(c));
  long double _Complex d = csqrtl(CMPLXL(-9.0L, 0.0L));
  printf("%.4f %.4f\n", (double)creall(d), (double)cimagl(d));
  return 0;
}
