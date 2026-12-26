// xtest-cplx-22: _Generic selects by the part's type: the part of a complex
// lvalue has the unqualified base type, and the part of a real operand keeps
// the operand's own type.
// FEATURES: lang.expr.generic lang.expr.member lang.decl.complex-declarator
#include <stdio.h>
int main(void) {
  int i = 7;
  double d = 2.5;
  float f = 1.5f;
  long double ld = 3.5L;
  double _Complex zc = 1.0 + 2.0i;
  printf("%d %d\n",
         _Generic(__imag__ i, int: 1, default: 0),
         _Generic(__real__ i, int: 1, default: 0));
  printf("%d %d\n",
         _Generic(__imag__ d, double: 1, default: 0),
         _Generic(__imag__ f, float: 1, default: 0));
  printf("%d\n", _Generic(__imag__ ld, long double: 1, default: 0));
  printf("%d %d\n",
         _Generic(__real__ zc, double: 1, default: 0),
         _Generic(__imag__ zc, double: 1, default: 0));
  printf("%d %d %d\n", (int)__imag__ i, (int)__imag__ d, (int)__imag__ ld);
  return 0;
}
