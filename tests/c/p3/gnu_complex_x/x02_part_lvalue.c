// xtest-cplx-02: __real__ / __imag__ as lvalues on float and long double
// _Complex: assignment, partial overwrite, visibility through the whole object.
// FEATURES: lang.decl.complex-declarator lang.expr.assign lang.expr.member
#include <stdio.h>
int main(void) {
  float _Complex f;
  __real__ f = 1.5f;
  __imag__ f = -2.5f;
  printf("%d %d\n", (int)(__real__ f * 2), (int)(__imag__ f * 2));
  long double _Complex l;
  __real__ l = 3.0L;
  __imag__ l = 4.0L;
  printf("%d %d\n", (int)__real__ l, (int)__imag__ l);
  /* overwriting one part keeps the other */
  __imag__ f = 8.0f;
  printf("%d %d\n", (int)__real__ f, (int)__imag__ f);
  __real__ l = -1.0L;
  printf("%d %d\n", (int)__real__ l, (int)__imag__ l);
  return 0;
}
