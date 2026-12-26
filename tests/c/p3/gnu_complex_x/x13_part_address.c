// xtest-cplx-13: &__real__ / &__imag__ yield pointers to the two components of
// the complex object; the components are adjacent (imag follows real).
// FEATURES: lang.decl.complex-declarator lang.expr.addr-deref lang.expr.pointer-arith
#include <stdio.h>
int main(void) {
  double _Complex z = 1.0 + 2.0i;
  double *pr = &__real__ z;
  double *pi = &__imag__ z;
  *pr = 5.0;
  *pi = 6.0;
  printf("%d %d\n", (int)__real__ z, (int)__imag__ z);
  printf("%d\n", pi - pr);
  printf("%d\n", (int)*pr + (int)*pi);
  double _Complex *pz = &z;
  __real__ *pz = 7.0;
  __imag__ *pz += 1.0;
  printf("%d %d\n", (int)__real__ z, (int)__imag__ z);
  return 0;
}
