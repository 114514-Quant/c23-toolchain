// FEATURES: lang.type.int-conv lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex c = CMPLX(3.7, 0.0);
  int i = c;             /* complex -> int: real part truncated */
  printf("%d\n", i);
  double _Complex d = CMPLX(-2.5, 9.0);
  long l = d;
  printf("%ld\n", l);
  return 0;
}
