// FEATURES: lang.type.float-conv lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex d = CMPLX(1.25, 2.5);
  float _Complex f = d;         /* narrowing */
  printf("%.2f %.2f\n", (double)crealf(f), (double)cimagf(f));
  long double _Complex l = f;   /* widening */
  printf("%.2f %.2f\n", (double)creall(l), (double)cimagl(l));
  double _Complex d2 = f;       /* widen back */
  printf("%.2f %.2f\n", creal(d2), cimag(d2));
  return 0;
}
