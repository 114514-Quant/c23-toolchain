// FEATURES: lang.decl.struct lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
struct pair {
  double _Complex z;
  double w;
};
int main(void) {
  struct pair s = { CMPLX(1.0, 2.0), 3.0 };
  printf("%.1f %.1f %.1f\n", creal(s.z), cimag(s.z), s.w);
  s.z = conj(s.z);
  printf("%.1f %.1f\n", creal(s.z), cimag(s.z));
  return 0;
}
