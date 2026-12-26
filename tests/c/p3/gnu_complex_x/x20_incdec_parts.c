// xtest-cplx-20: ++ and -- on the part lvalues (prefix form): the value of the
// expression is the new part value, and the change is visible in the object.
// FEATURES: lang.expr.incdec lang.expr.member lang.decl.complex-declarator
#include <stdio.h>
int main(void) {
  double _Complex z = 1.0 + 2.0i;
  int v = (int)++__real__ z;
  printf("%d %d %d\n", v, (int)__real__ z, (int)__imag__ z);
  v = (int)--__imag__ z;
  printf("%d %d %d\n", v, (int)__real__ z, (int)__imag__ z);
  float _Complex f = 0.5f + 0.5fi;
  ++__real__ f;
  --__imag__ f;
  printf("%d %d\n", (int)__real__ f, (int)(4 * __imag__ f));
  long double _Complex l = 2.0L;
  ++__imag__ l;
  printf("%d %d\n", (int)__real__ l, (int)__imag__ l);
  return 0;
}
