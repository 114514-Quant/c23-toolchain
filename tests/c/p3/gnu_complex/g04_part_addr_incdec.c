// gnu-complex-04: address-of and ++/-- on the parts of a complex object.
// FEATURES: lang.decl.complex-declarator lang.expr.member lang.expr.incdec lang.expr.pointer-arith
#include <stdio.h>
int main(void) {
  double _Complex z = 10.0 + 20.0i;
  double *pr = &__real__ z;
  double *pi = &__imag__ z;
  *pr += 1.0;                     /* 11 + 20i */
  *pi -= 5.0;                     /* 11 + 15i */
  printf("%d %d\n", (int)__real__ z, (int)__imag__ z);   /* 11 15 */
  ++__real__ z;                   /* 12 + 15i */
  --__imag__ z;                   /* 12 + 14i */
  printf("%d %d\n", (int)__real__ z, (int)__imag__ z);   /* 12 14 */
  ++*pr;                          /* 13 + 14i */
  --*pi;                          /* 13 + 13i */
  printf("%d %d\n", (int)__real__ z, (int)__imag__ z);   /* 13 13 */
  /* the two part addresses are distinct and hit the right bytes */
  printf("%d\n", pr != pi);       /* 1 */
  return 0;
}
