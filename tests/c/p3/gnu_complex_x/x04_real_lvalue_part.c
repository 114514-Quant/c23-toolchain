// xtest-cplx-04: __real__ of a real lvalue is itself an lvalue (GCC extension):
// it can be assigned, compound-assigned and address-taken; __imag__ of a real
// operand is a read-only zero of the same type.
// FEATURES: lang.expr.member lang.expr.assign lang.expr.addr-deref
#include <stdio.h>
int main(void) {
  double d = 1.0;
  __real__ d = 4.5;                        /* writes d itself */
  printf("%d\n", (int)(2 * __real__ d));
  __real__ d += 0.5;                       /* 5.0 */
  printf("%d\n", (int)__real__ d);
  double *p = &__real__ d;                 /* address of the part == &d */
  *p = 6.25;
  printf("%d\n", (int)(4 * d));
  printf("%d\n", d == 6.25);
  printf("%d %d\n", (int)__imag__ d, sizeof(__imag__ d) == sizeof(double));
  return 0;
}
