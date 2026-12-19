// FEATURES: lang.init.struct lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
struct inner { double _Complex z; };
struct outer { struct inner in; double d; };
static struct outer o = { { CMPLX(9.0, 8.0) }, 7.0 };
int main(void) {
  printf("%.1f %.1f %.1f\n", creal(o.in.z), cimag(o.in.z), o.d);
  return 0;
}
