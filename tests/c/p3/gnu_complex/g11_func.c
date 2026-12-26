// gnu-complex-11: imaginary constants and parts across function calls.
// FEATURES: lang.decl.complex-declarator lang.func.float-args lang.expr.member
#include <stdio.h>
static double imag_of(double _Complex z) { return __imag__ z; }
static double real_of(double _Complex z) { return __real__ z; }
static double _Complex times_i(double _Complex z) { return 2.0 * z; }
int main(void) {
  printf("%d\n", (int)imag_of(3.0i));          /* 3 */
  printf("%d\n", (int)real_of(3.0i));          /* 0 */
  double _Complex w = times_i(1.0 + 1.0i);     /* 2 + 2i */
  printf("%d %d\n", (int)__real__ w, (int)__imag__ w);   /* 2 2 */
  /* an imaginary constant converts to a parameter of complex type */
  double _Complex arg = 2.0i;
  printf("%d\n", (int)imag_of(arg));           /* 2 */
  return 0;
}
