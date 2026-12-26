// gnu-complex-09: __real__ / __imag__ of real (non-complex) operands.
// FEATURES: lang.decl.complex-declarator lang.expr.member lang.expr.assign
#include <stdio.h>
int main(void) {
  int i = 42;
  double d = 2.5;
  printf("%d\n", (int)__real__ i);     /* 42 */
  printf("%d\n", (int)__imag__ i);     /* 0 */
  printf("%d\n", (int)__real__ d);     /* 2 */
  printf("%d\n", (int)__imag__ d);     /* 0 */
  /* __real__ of a real lvalue is the lvalue itself: assignment goes to the object */
  __real__ i = 7;
  printf("%d\n", i);                   /* 7 */
  __real__ d = 9.5;
  printf("%d\n", (int)d);              /* 9 */
  /* __imag__ of a real lvalue is a zero rvalue of the same type */
  double z = __imag__ d;
  printf("%d\n", (int)z);              /* 0 */
  return 0;
}
