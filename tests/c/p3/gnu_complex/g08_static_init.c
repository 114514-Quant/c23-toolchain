// gnu-complex-08: imaginary constants in static initializers (constant expressions).
// FEATURES: lang.decl.complex-declarator lang.init.scalar lang.lex.float-suffix
#include <stdio.h>
static double _Complex g = 2.5i;          /* 0 + 2.5i */
static double _Complex h = 1.0 + 3.0i;    /* 1 + 3i */
static float _Complex gf = 1.5fi;
struct S { double _Complex z; };
static struct S s = { 4.0i };
int main(void) {
  printf("%d %d\n", (int)__real__ g, (int)__imag__ g);    /* 0 2 */
  printf("%d %d\n", (int)__real__ h, (int)__imag__ h);    /* 1 3 */
  printf("%d %d\n", (int)__real__ gf, (int)__imag__ gf);  /* 0 1 */
  printf("%d %d\n", (int)__real__ s.z, (int)__imag__ s.z);/* 0 4 */
  return 0;
}
