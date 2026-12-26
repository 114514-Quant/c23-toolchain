// gnu-complex-10: _Generic selection on complex types and imaginary constants.
// FEATURES: lang.expr.generic lang.decl.complex-declarator lang.lex.float-suffix
#include <stdio.h>
int main(void) {
  double _Complex z = 1.0i;
  int t1 = _Generic(z, float _Complex: 1, double _Complex: 2, int: 3);
  int t2 = _Generic(2.0i, float _Complex: 1, double _Complex: 2, int: 3);
  int t3 = _Generic(1.5fi, float _Complex: 1, double _Complex: 2);
  int t4 = _Generic(__real__ z, float: 1, double: 2, int: 3);
  int t5 = _Generic(__imag__ 2.0i, float: 1, double: 2, int: 3);
  printf("%d %d %d %d %d\n", t1, t2, t3, t4, t5);   /* 2 2 1 2 2 */
  return 0;
}
