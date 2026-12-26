// gnu-complex-02: __real__ / __imag__ as assignable lvalues (GNU extension).
// FEATURES: lang.decl.complex-declarator lang.expr.assign lang.expr.member
#include <stdio.h>
int main(void) {
  double _Complex z;
  __real__ z = 7.0;
  __imag__ z = -2.0;
  printf("%d %d\n", (int)__real__ z, (int)__imag__ z);   /* 7 -2 */
  /* assignment through the part is an lvalue: chained assignment works */
  double a, b;
  a = __real__ z;
  b = __imag__ z;
  printf("%d %d\n", (int)a, (int)b);                     /* 7 -2 */
  return 0;
}
