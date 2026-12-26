// xtest-cplx-17: const-qualified complex objects: parts stay readable, and the
// part of a const object is a const lvalue of the unqualified base type.
// FEATURES: lang.type.qualifiers lang.decl.complex-declarator lang.expr.generic
#include <stdio.h>
int main(void) {
  const double _Complex z = 1.5 + 2.5i;
  printf("%d %d\n", (int)__real__ z, (int)__imag__ z);
  printf("%d\n", _Generic(__real__ z, double: 1, default: 0));
  const double _Complex arr[2] = { 1.0i, 2.0 + 3.0i };
  printf("%d %d\n", (int)__imag__ arr[0], (int)__real__ arr[1]);
  return 0;
}
