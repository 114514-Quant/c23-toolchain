// xtest-cplx-14: _Generic and sizeof over the complex types and their parts:
// a part is a plain real lvalue of the base kind, unqualified.
// FEATURES: lang.expr.generic lang.expr.sizeof lang.decl.complex-declarator
#include <stdio.h>
_Static_assert(sizeof(float _Complex) == 2 * sizeof(float), "fc");
_Static_assert(sizeof(double _Complex) == 2 * sizeof(double), "dc");
_Static_assert(sizeof(long double _Complex) == 2 * sizeof(long double), "ldc");
int main(void) {
  float _Complex f;
  double _Complex d;
  long double _Complex l;
  printf("%d %d %d\n", (int)sizeof(f), (int)sizeof(d), (int)sizeof(l));
  printf("%d %d\n", (int)sizeof(__real__ d), (int)sizeof(__imag__ f));
  printf("%d %d %d\n",
         _Generic(f, float _Complex: 1, default: 0),
         _Generic(d, double _Complex: 1, default: 0),
         _Generic(l, long double _Complex: 1, default: 2));
  printf("%d %d %d\n",
         _Generic(__real__ f, float: 1, default: 0),
         _Generic(__imag__ d, double: 1, default: 0),
         _Generic(__real__ l, long double: 1, default: 0));
  printf("%d\n", (int)sizeof(d + d));
  return 0;
}
