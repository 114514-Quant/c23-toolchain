// gnu-complex-06: the type of an imaginary constant follows its floating suffix.
// FEATURES: lang.decl.complex-declarator lang.lex.float-suffix lang.expr.generic
#include <stdio.h>
_Static_assert(sizeof(2.0i) == sizeof(double _Complex), "2.0i is double _Complex");
_Static_assert(sizeof(1.5fi) == sizeof(float _Complex), "1.5fi is float _Complex");
_Static_assert(sizeof(2.0Li) == sizeof(long double _Complex), "2.0Li is long double _Complex");
int main(void) {
  printf("%d\n", sizeof(2.0i) == 2 * sizeof(double));        /* 1 */
  printf("%d\n", sizeof(1.5fi) == 2 * sizeof(float));        /* 1 */
  printf("%d\n", sizeof(2.0Li) == 2 * sizeof(long double));  /* 1 */
  /* _Generic sees the complex type of the constant */
  int t1 = _Generic(2.0i, float _Complex: 1, double _Complex: 2, long double _Complex: 3, int: 4);
  int t2 = _Generic(1.5fi, float _Complex: 1, double _Complex: 2);
  int t3 = _Generic(2.0Li, long double _Complex: 3, double _Complex: 2);
  printf("%d %d %d\n", t1, t2, t3);   /* 2 1 3 */
  return 0;
}
