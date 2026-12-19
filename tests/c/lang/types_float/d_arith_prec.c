// FEATURES: lang.type.double-arith
// MODE: run
// double precision: 53-bit significand effects
#include <stdio.h>
#include <float.h>

int main(void) {
  /* 0.1+0.2 != 0.3 in double (unlike float) */
  printf("%d\n", (int)(0.1 + 0.2 == 0.3));
  printf("%d\n", (int)(0.1 + 0.2 > 0.3));
  printf("%d\n", (int)(0.5 + 0.25 == 0.75));
  printf("%d\n", (int)(1.0 / 3.0 * 3.0 == 1.0));
  printf("%d\n", (int)(0.1 * 10.0 == 1.0));
  printf("%d\n", (int)(0.1 + 0.7 == 0.8));
  /* 2^53 boundary */
  double big = 9007199254740992.0; /* 2^53 */
  printf("%d\n", (int)(big + 1.0 == big));
  printf("%d\n", (int)(9007199254740993.0 == big));
  printf("%d\n", (int)(big + 2.0 == big + 2.0));
  /* 1e16 boundary: ULP is 2, ties round to even mantissa */
  double e16 = 1e16;
  printf("%d\n", (int)(e16 + 1.0 == e16));
  printf("%d\n", (int)(e16 + 1.0 == e16 + 2.0));
  printf("%d\n", (int)(e16 + 2.0 > e16));
  printf("%d\n", (int)(1.0 + DBL_EPSILON > 1.0));
  printf("%d\n", (int)(1.0 + DBL_EPSILON / 2.0 == 1.0));
  return 0;
}
