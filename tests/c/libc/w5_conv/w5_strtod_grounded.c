// FEATURES: libc.stdlib.strtod
// EXIT: 0
/* C23 7.24.1.8p9: correctly rounded conversion, ties to even, decimal
 * halfway cases that must not be computed by naive multiplication. */
#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
static int bits(double d, unsigned long long want) {
  unsigned long long u;
  memcpy(&u, &d, 8);
  return u == want;
}
int main(void) {
  /* 2^-1074 = 4.94065645841246544e-324, the smallest subnormal */
  if (!bits(strtod("4.94065645841246544e-324", 0), 1ULL)) return 1;
  /* half of the smallest subnormal rounds to even (0) */
  if (!bits(strtod("2.47032822920623272e-324", 0), 0ULL)) return 2;
  /* 1.5 ulp above 0 -> 1 subnormal */
  if (!bits(strtod("7.40998468761869816e-324", 0), 1ULL)) return 3;
  /* 2.5 subnormals -> 2 (ties to even) */
  if (!bits(strtod("1.23216411460311636e-323", 0), 2ULL)) return 4;
  /* 3.5 subnormals -> 4 (ties to even) */
  if (!bits(strtod("1.729229760444362904617991e-323", 0), 4ULL)) return 5;
  /* DBL_MAX exact */
  if (!bits(strtod("1.7976931348623157e308", 0), 0x7fefffffffffffffULL)) return 6;
  /* halfway between DBL_MAX and 2^1024 rounds to even -> DBL_MAX */
  if (!bits(strtod("1.7976931348623158e308", 0), 0x7fefffffffffffffULL)) return 7;
  /* 1 + 2^-52 is not representable; ties to even -> 1.0 */
  if (!bits(strtod("1.00000000000000011102230246251565404236316680908203125", 0), 0x3ff0000000000000ULL)) return 8;
  /* 1 + 3*2^-53 rounds up to 1 + 2^-52 */
  if (!bits(strtod("1.00000000000000033306690738754696212708950042724609375", 0), 0x3FF0000000000002ULL)) return 9;
  return 0;
}
