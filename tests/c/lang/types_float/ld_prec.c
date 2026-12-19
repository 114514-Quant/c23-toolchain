// FEATURES: lang.type.long-double
// MODE: run
// long double precision: 64-bit significand differs from double
#include <stdio.h>

int main(void) {
  long double third = 1.0L / 3.0L;
  printf("%lld\n", (long long)(third * 1.0e18L)); /* 333333333333333333 */
  double dthird = 1.0 / 3.0;
  printf("%lld\n", (long long)(dthird * 1.0e18)); /* 333333333333333312 */
  printf("%d\n", (int)(third > (long double)dthird));
  printf("%d\n", (int)((double)third == dthird));
  /* 80-bit literals are closer to the decimal value than double literals */
  printf("%d\n", (int)(0.1L < 0.1));
  printf("%d\n", (int)(0.1L > 0.0999999999999999L));
  printf("%d\n", (int)(0.3L > 0.3));
  printf("%d\n", (int)(0.7L > 0.7));
  printf("%d\n", (int)(0.9L < 0.9));
  printf("%d\n", (int)(0.5L == 0.5));
  return 0;
}
