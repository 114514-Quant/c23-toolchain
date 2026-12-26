// xtest-cplx-05: the imaginary marker i/I/j/J combines with f/F/l/L in either
// order; the marker alone gives double _Complex, f gives float _Complex and l
// gives long double _Complex, whatever the spelling.
// FEATURES: lang.lex.float-suffix lang.decl.complex-declarator lang.expr.generic
#include <stdio.h>
int main(void) {
  printf("%d %d %d %d\n", (int)__imag__ 1.5i, (int)__imag__ 1.5I, (int)__imag__ 1.5j, (int)__imag__ 1.5J);
  printf("%d %d %d %d\n", (int)__imag__ 2.5fi, (int)__imag__ 2.5if, (int)__imag__ 2.5Fj, (int)__imag__ 2.5JF);
  printf("%d %d %d %d\n", (int)__imag__ 3.5li, (int)__imag__ 3.5il, (int)__imag__ 3.5Lj, (int)__imag__ 3.5JL);
  printf("%d %d %d\n", sizeof(1.0i) == 2 * sizeof(double), sizeof(1.0if) == 2 * sizeof(float), sizeof(1.0il) == 2 * sizeof(long double));
  printf("%d %d\n", sizeof(1.0li) == 2 * sizeof(long double), sizeof(1.0fi) == 2 * sizeof(float));
  printf("%d ", _Generic(1.0j, float _Complex: 1, double _Complex: 2, long double _Complex: 3));
  printf("%d ", _Generic(1.0jf, float _Complex: 1, double _Complex: 2, long double _Complex: 3));
  printf("%d\n", _Generic(1.0jL, float _Complex: 1, double _Complex: 2, long double _Complex: 3));
  printf("%d %d\n", (int)__imag__ -2.5i, (int)__imag__ (-2.5i));
  return 0;
}
