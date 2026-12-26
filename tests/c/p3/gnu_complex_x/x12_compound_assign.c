// xtest-cplx-12: compound assignment on the part lvalues, with int and
// floating right-hand sides, on all three complex kinds.
// FEATURES: lang.expr.compound-assign lang.expr.member lang.decl.complex-declarator
#include <stdio.h>
int main(void) {
  double _Complex z = 1.0 + 2.0i;
  __real__ z += 10;              /* int RHS converts to double */
  __imag__ z *= 3;
  printf("%d %d\n", (int)__real__ z, (int)__imag__ z);
  __real__ z -= 0.5;
  __imag__ z /= 2;
  printf("%d %d\n", (int)(2 * __real__ z), (int)__imag__ z);
  float _Complex f = 4.0f + 8.0fi;
  __real__ f *= 0.5f;
  __imag__ f += 1.5f;
  printf("%d %d\n", (int)__real__ f, (int)__imag__ f);
  long double _Complex l = 1.0L;
  __imag__ l += 0.25L;
  printf("%d %d\n", (int)__real__ l, (int)(4 * __imag__ l));
  return 0;
}
