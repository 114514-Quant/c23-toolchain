// FEATURES: lang.init.struct lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
struct s { double _Complex z; int n; };
static struct s g = { { CMPLX(4.0, 5.0) }, 6 };
int main(void) {
  printf("%.1f %.1f %d\n", creal(g.z), cimag(g.z), g.n);
  return 0;
}
