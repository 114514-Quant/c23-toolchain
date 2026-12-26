// FEATURES: libc.tgmath.fabs lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <tgmath.h>
#include <complex.h>
int main(void) {
  double _Complex z = CMPLX(3.0, 4.0);
  printf("%.1f\n", fabs(z));     /* cabs -> 5 */
  printf("%.1f\n", fabs(-2.5));  /* real -> 2.5 */
  return 0;
}
