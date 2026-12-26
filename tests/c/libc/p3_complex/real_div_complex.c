// FEATURES: lang.type.float-arith lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
#include <complex.h>
int main(void) {
  double _Complex c = 1.0 / (1.0 + 2.0 * I);   /* (1-2i)/5 */
  printf("%.2f %.2f\n", creal(c), cimag(c));
  return 0;
}
