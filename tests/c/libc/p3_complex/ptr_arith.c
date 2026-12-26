// FEATURES: lang.decl.array-declarator lang.decl.pointer-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex a[4];
  for (int i = 0; i < 4; i++)
    a[i] = CMPLX((double)i, -(double)i);
  double _Complex *p = a;
  double s = 0.0;
  for (int i = 0; i < 4; i++)
    s += creal(p[i]) + cimag(p[i]);
  printf("%.1f\n", s);
  p++;   /* pointer arithmetic steps by sizeof(double _Complex) */
  printf("%.1f %.1f\n", creal(*p), cimag(*p));
  return 0;
}
