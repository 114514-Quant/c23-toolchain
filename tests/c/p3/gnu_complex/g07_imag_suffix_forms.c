// gnu-complex-07: i/I/j/J markers, combined with f/l in either order.
// FEATURES: lang.lex.float-suffix lang.decl.complex-declarator
#include <stdio.h>
int main(void) {
  double _Complex a = 2.0i, b = 2.0I, c = 2.0j, d = 2.0J;
  printf("%d %d %d %d\n", (int)__imag__ a, (int)__imag__ b, (int)__imag__ c, (int)__imag__ d);  /* 2 2 2 2 */
  float _Complex e = 1.5fi, f = 1.5if, g = 2.5Fj, h = 2.5jF;
  printf("%d %d %d %d\n", (int)__imag__ e, (int)__imag__ f, (int)__imag__ g, (int)__imag__ h);  /* 1 1 2 2 */
  double _Complex i1 = 1.5li, i2 = 1.5il;
  printf("%d %d\n", (int)__imag__ i1, (int)__imag__ i2);   /* 1 1 */
  long double _Complex i3 = 2.5Lj, i4 = 2.5jL;
  printf("%d %d\n", (int)__imag__ i3, (int)__imag__ i4);   /* 2 2 */
  return 0;
}
