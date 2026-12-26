/* XSI <math.h> constants (glibc values, binary64): e-group. */
#define _XOPEN_SOURCE 700
#include <math.h>
// FEATURES: libc.math_posix.M_E libc.math_posix.M_LOG2E libc.math_posix.M_LOG10E libc.math_posix.M_LN2 libc.math_posix.M_LN10
// EXIT: 0
int main(void) {
  if (M_E != 0x1.5bf0a8b145769p+1) return 1;        /* M_E */
  if (M_LOG2E != 0x1.71547652b82fep+0) return 2;
  if (M_LOG10E != 0x1.bcb7b1526e50ep-2) return 3;
  if (M_LN2 != 0x1.62e42fefa39efp-1) return 4;
  if (M_LN10 != 0x1.26bb1bbb55516p+1) return 5;
  return 0;
}
