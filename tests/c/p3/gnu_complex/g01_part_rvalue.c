// gnu-complex-01: __real__ / __imag__ of complex lvalues and rvalues (GNU extension).
// FEATURES: lang.decl.complex-declarator lang.expr.member lang.type.float-arith
#include <stdio.h>
int main(void) {
  double _Complex z = 3.0 + 4.0i;
  printf("%d\n", (int)__real__ z);            /* 3 */
  printf("%d\n", (int)__imag__ z);            /* 4 */
  /* parts of an rvalue expression */
  printf("%d\n", (int)__real__ (z + z));      /* 6 */
  printf("%d\n", (int)__imag__ (z + z));      /* 8 */
  /* parts of a function-style complex expression */
  double _Complex w = 2.0i;
  printf("%d\n", (int)__real__ w);            /* 0 */
  printf("%d\n", (int)__imag__ w);            /* 2 */
  return 0;
}
