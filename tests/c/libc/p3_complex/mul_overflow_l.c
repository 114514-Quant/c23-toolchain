// FEATURES: lang.type.float-arith
// ORACLE: any
#include <complex.h>
#include <math.h>
#include <stdio.h>
int main(void) {
  long double _Complex a = CMPLXL(1e3000L, 2e3000L), b = CMPLXL(3e3000L, 1e3000L);
  long double _Complex m = a * b;   /* __mulxc3: overflow -> NaN + inf*L */
  printf("%d %d\n", isinf(creall(m)), isinf(cimagl(m)));
  return 0;
}
