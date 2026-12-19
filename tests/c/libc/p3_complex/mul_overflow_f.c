// FEATURES: lang.type.float-arith
// ORACLE: any
#include <complex.h>
#include <math.h>
#include <stdio.h>
int main(void) {
  float _Complex a = CMPLXF(1e30f, 2e30f), b = CMPLXF(3e30f, 1e30f);
  float _Complex m = a * b;   /* __mulsc3: overflow -> NaN + inf*f */
  printf("%d %d\n", isinf(crealf(m)), isinf(cimagf(m)));
  return 0;
}
