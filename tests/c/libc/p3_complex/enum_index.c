// FEATURES: lang.stmt.switch lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
enum { A, B, C };
int main(void) {
  double _Complex t[3] = { CMPLX(1.0, 0.0), CMPLX(0.0, 1.0), CMPLX(1.0, 1.0) };
  double s = 0.0;
  for (int i = A; i <= C; i++)
    s += creal(t[i]) + cimag(t[i]);
  printf("%.1f\n", s);
  return 0;
}
