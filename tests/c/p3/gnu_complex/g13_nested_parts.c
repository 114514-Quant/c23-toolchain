// gnu-complex-13: nested part operators and parts of converted values.
// FEATURES: lang.decl.complex-declarator lang.expr.member lang.expr.cast
#include <stdio.h>
int main(void) {
  double _Complex z = 3.0 + 4.0i;
  /* __real__ z is a double: __imag__ of it is 0.0 */
  printf("%d\n", (int)__imag__ __real__ z);    /* 0 */
  printf("%d\n", (int)__real__ __imag__ z);    /* 4 */
  printf("%d\n", (int)__imag__ __imag__ z);    /* 0 */
  /* the imaginary part of an imaginary constant */
  printf("%d\n", (int)__imag__ 2.5i);          /* 2 */
  printf("%d\n", (int)__real__ 2.5i);          /* 0 */
  /* parts of a cast complex value */
  double _Complex w = (double _Complex)5.0;    /* 5 + 0i */
  printf("%d %d\n", (int)__real__ w, (int)__imag__ w);  /* 5 0 */
  return 0;
}
