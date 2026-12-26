// gnu-complex-14: hexadecimal floating constants with an imaginary marker.
// FEATURES: lang.lex.float-hex lang.decl.complex-declarator
#include <stdio.h>
int main(void) {
  double _Complex a = 0x1.8p1i;      /* 3.0i */
  printf("%d %d\n", (int)__real__ a, (int)__imag__ a);   /* 0 3 */
  double _Complex b = 0x1p-1i;       /* 0.5i */
  printf("%d\n", (int)(8 * __imag__ b));   /* 4 */
  return 0;
}
