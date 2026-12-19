// FEATURES: lang.type.float-conv lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex c = 2 + 3 * I;
  printf("%.1f %.1f\n", creal(c), cimag(c));
  int i = 4;
  double _Complex d = i;
  printf("%.1f %.1f\n", creal(d), cimag(d));
  return 0;
}
