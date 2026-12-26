// xtest-cplx-16: parts of struct members and array elements as lvalues:
// assignment, compound assignment, and access through pointers into arrays.
// FEATURES: lang.init.designated lang.expr.member lang.expr.pointer-arith
#include <stdio.h>
struct S { double _Complex z; int tag; };
static struct S s = { .z = 1.0 + 2.0i, .tag = 5 };
static double _Complex a[4] = { 0.0, 1.0i, 2.0 + 3.0i, 4.0i };
int main(void) {
  __real__ s.z = 10.0;
  __imag__ s.z += 100.0;
  printf("%d %d %d\n", (int)__real__ s.z, (int)__imag__ s.z, (int)__real__ a[0]);
  __real__ a[0] = 7.0;
  __imag__ a[1] = 8.0;
  __imag__ a[2] *= 2.0;
  __real__ a[3] -= 1.0;
  printf("%d %d\n", (int)__real__ a[0], (int)__imag__ a[1]);
  printf("%d %d\n", (int)__real__ a[2], (int)__imag__ a[2]);
  double _Complex *p = &a[2];
  __real__ p[0] = 1.0;
  __imag__ *(p + 1) = 9.0;
  printf("%d %d\n", (int)__real__ a[2], (int)__imag__ a[3]);
  return 0;
}
