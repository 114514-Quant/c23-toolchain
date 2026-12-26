// xtest-cplx-09: conversions between float/double/long double _Complex kinds,
// implicit and explicit, through assignment, arguments and returns.
// FEATURES: lang.type.float-conv lang.decl.complex-declarator lang.expr.cast
#include <stdio.h>
static double _Complex to_d(float _Complex f) { return f; }
static long double _Complex to_ld(double _Complex d) { return d; }
static float _Complex to_f(double _Complex d) { return (float _Complex)d; }
int main(void) {
  float _Complex f = 1.5f + 2.5fi;
  double _Complex d = f;                       /* implicit widening */
  printf("%d %d\n", (int)__real__ d, (int)__imag__ d);
  long double _Complex l = to_ld(d);
  printf("%d %d\n", (int)__real__ l, (int)__imag__ l);
  float _Complex f2 = to_f(1.75 + 0.25i);      /* narrowing via cast */
  printf("%d %d\n", (int)(4 * __real__ f2), (int)(4 * __imag__ f2));
  double _Complex d2 = to_d(f);
  printf("%d %d\n", (int)(2 * __real__ d2), (int)(2 * __imag__ d2));
  return 0;
}
