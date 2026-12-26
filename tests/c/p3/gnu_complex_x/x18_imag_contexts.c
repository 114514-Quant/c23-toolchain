// xtest-cplx-18: imaginary constants in argument, return and initializer
// positions, and imaginary arithmetic folding into real scalars.
// FEATURES: lang.type.float-arith lang.lex.float-suffix lang.decl.complex-declarator
#include <stdio.h>
static double _Complex twice(double _Complex z) { return z + z; }
static double imag_of(double _Complex z) { return __imag__ z; }
int main(void) {
  printf("%d\n", (int)imag_of(2.5i));
  printf("%d\n", (int)__imag__ twice(1.5i));
  double _Complex z = twice(1.0 + 1.0i);
  printf("%d %d\n", (int)__real__ z, (int)__imag__ z);
  double d = 0.5i * 2.0i;      /* -1.0, folded */
  printf("%d\n", (int)d);
  float f = __imag__ 3.5if;    /* 3.5f */
  printf("%d\n", (int)(2 * f));
  return 0;
}
