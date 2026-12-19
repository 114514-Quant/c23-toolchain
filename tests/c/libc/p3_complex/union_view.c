// FEATURES: lang.decl.union lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
union u { double _Complex z; double d[2]; };
int main(void) {
  union u v;
  v.z = CMPLX(1.5, 2.5);
  printf("%.1f %.1f\n", v.d[0], v.d[1]);
  return 0;
}
