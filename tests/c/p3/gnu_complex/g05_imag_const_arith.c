// gnu-complex-05: arithmetic with imaginary constants (GNU extension).
// FEATURES: lang.decl.complex-declarator lang.lex.float-suffix lang.type.float-arith
#include <stdio.h>
int main(void) {
  double _Complex a = 2.0i + 1.5;        /* 1.5 + 2i */
  printf("%d %d\n", (int)(__real__ a * 2), (int)__imag__ a);   /* 3 2 */
  double _Complex b = 2.0i * 3.0;        /* 0 + 6i */
  printf("%d %d\n", (int)__real__ b, (int)__imag__ b);         /* 0 6 */
  double _Complex c = -2.0i;             /* -0 - 2i */
  printf("%d %d\n", (int)__real__ c, (int)__imag__ c);         /* 0 -2 */
  double _Complex d = 1.0 + 2.0i + 3.0 + 4.0i;   /* 4 + 6i */
  printf("%d %d\n", (int)__real__ d, (int)__imag__ d);         /* 4 6 */
  return 0;
}
