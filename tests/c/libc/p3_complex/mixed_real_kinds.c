// FEATURES: lang.type.uac lang.type.float-arith
// ORACLE: any
#include <complex.h>
#include <stdio.h>
int main(void) {
  double _Complex a = CMPLX(1.0, 2.0);
  float f = 0.5f;
  long double l = 10.0L;
  double _Complex p = a + f;    /* float promotes to double */
  double _Complex q = a + l;    /* long double promotes: result long double _Complex,
                                   assigned to double _Complex */
  printf("%.1f %.1f\n", creal(p), cimag(p));
  printf("%.1f %.1f\n", (double)creal(q), (double)cimag(q));
  return 0;
}
