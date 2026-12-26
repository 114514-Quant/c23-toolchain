/* XSI <math.h> constants (glibc values, binary64): sqrt group. */
#define _XOPEN_SOURCE 700
#include <math.h>
// FEATURES: libc.math_posix.M_2_SQRTPI libc.math_posix.M_SQRT2 libc.math_posix.M_SQRT1_2
// EXIT: 0
int main(void) {
  if (M_2_SQRTPI != 0x1.20dd750429b6dp+0) return 1;  /* 2/sqrt(pi) */
  if (M_SQRT2 != 0x1.6a09e667f3bcdp+0) return 2;
  if (M_SQRT1_2 != 0x1.6a09e667f3bcdp-1) return 3;
  return 0;
}
