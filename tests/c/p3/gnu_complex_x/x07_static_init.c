// xtest-cplx-07: imaginary constants and folded part expressions in static
// initializers: complex objects, real scalars, struct members, array elements.
// FEATURES: lang.init.scalar lang.init.designated lang.expr.const-expr lang.decl.complex-declarator
#include <stdio.h>
static double _Complex g1 = 2.5i;
static double _Complex g2 = 1.0 + 3.0i;
static double _Complex g3 = 2.0i * 3.0i;          /* -6 + 0i */
static double r1 = __real__(1.0 + 2.0i);          /* 1.0 */
static double i1 = __imag__(1.0 + 2.0i);          /* 2.0 */
static double i2 = __imag__ 2.5i;                 /* 2.5 */
static float _Complex g4 = 1.5fi;
static long double _Complex g5 = -2.5Li;
struct S { double _Complex z; int tag; };
static struct S gs = { .z = 4.0i, .tag = 7 };
static double _Complex ga[3] = { 1.0i, 2.0 + 1.0i, 3.0i * 2.0i };
int main(void) {
  printf("%d %d\n", (int)__real__ g1, (int)__imag__ g1);
  printf("%d %d\n", (int)__real__ g2, (int)__imag__ g2);
  printf("%d %d\n", (int)__real__ g3, (int)__imag__ g3);
  printf("%d %d\n", (int)r1, (int)i1);
  printf("%d\n", (int)i2);
  printf("%d %d\n", (int)__imag__ g4, (int)__imag__ g5);
  printf("%d %d %d\n", (int)__imag__ gs.z, gs.tag, (int)__real__ gs.z);
  printf("%d %d %d\n", (int)__imag__ ga[0], (int)__imag__ ga[1], (int)__real__ ga[2]);
  return 0;
}
