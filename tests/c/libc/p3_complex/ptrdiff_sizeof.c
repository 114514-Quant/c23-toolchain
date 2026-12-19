// FEATURES: lang.decl.pointer-declarator lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
int main(void) {
  double d[2] = {1.0, 2.0};
  double _Complex *z = (double _Complex *)d;
  printf("%.1f %.1f\n", creal(*z), cimag(*z));
  return 0;
}
