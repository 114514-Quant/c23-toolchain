// FEATURES: lang.init.struct lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
struct zpair { double _Complex a, b; };
static struct zpair v[2] = {
  { CMPLX(1.0, 2.0), CMPLX(3.0, 4.0) },
  { CMPLX(5.0, 6.0), CMPLX(7.0, 8.0) },
};
int main(void) {
  double s = 0.0;
  for (int i = 0; i < 2; i++)
    s += creal(v[i].a) + cimag(v[i].b);
  printf("%.1f\n", s);
  return 0;
}
