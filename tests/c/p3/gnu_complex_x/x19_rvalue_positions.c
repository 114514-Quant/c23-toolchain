// xtest-cplx-19: parts of compound literals, cast rvalues and arithmetic rvalues.
// FEATURES: lang.expr.member lang.init.compound-literal lang.expr.cast
#include <stdio.h>
int main(void) {
  printf("%d\n", (int)__real__ (double _Complex){2.0 + 3.0i});
  printf("%d\n", (int)__imag__ (double _Complex){2.0 + 3.0i});
  double _Complex w = 6.0 + 7.0i;
  printf("%d %d\n", (int)__real__ (double _Complex)w, (int)__imag__ (double _Complex)w);
  double _Complex a = (1.0 + 1.0i) * (2.0 + 2.0i);
  printf("%d %d\n", (int)__real__ a, (int)__imag__ a);
  return 0;
}
