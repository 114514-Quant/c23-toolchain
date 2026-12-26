// gnu-complex-03: compound assignment on the parts of a complex object.
// FEATURES: lang.decl.complex-declarator lang.expr.compound-assign lang.expr.member
#include <stdio.h>
int main(void) {
  double _Complex z = 1.0 + 1.0i;
  __real__ z += 4.0;              /* 5 + 1i */
  __imag__ z *= 3.0;              /* 5 + 3i */
  __real__ z -= 1.5;              /* 3.5 + 3i */
  __imag__ z /= 1.5;              /* 3.5 + 2i */
  printf("%d %d\n", (int)(__real__ z * 2), (int)__imag__ z);  /* 7 2 */
  return 0;
}
