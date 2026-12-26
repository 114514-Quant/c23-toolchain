// FEATURES: lang.lex.float-suffix lang.type.float-arith
// ORACLE: any
#include <stdio.h>
#include <float.h>
int main(void) {
  printf("%d %d\n", (int)sizeof(long double), LDBL_MANT_DIG);
  printf("%d %d\n", DBL_MAX_EXP, DBL_MIN_EXP);
  long double x = 9223372036854775807.0L;   /* 2^63-1, exact in 64-bit mantissa */
  long double y = 9223372036854775808.0L;   /* 2^63 */
  printf("%d %d\n", (long long)x == 9223372036854775807LL, (unsigned long long)y == 9223372036854775808ULL);
  printf("%d %d\n", (int)(1.5L * 2), (int)(0.5L + 0.25L) );
  return 0;
}
