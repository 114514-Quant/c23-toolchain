/* X.6 <math.h> XSI constants (glibc values, binary64): pi group. */
#define _XOPEN_SOURCE 700
#include <math.h>
// FEATURES: libc.math_posix.M_PI libc.math_posix.M_PI_2 libc.math_posix.M_PI_4 libc.math_posix.M_1_PI libc.math_posix.M_2_PI
// EXIT: 0
int main(void) {
  if (M_PI != 0x1.921fb54442d18p+1) return 1;
  if (M_PI_2 != 0x1.921fb54442d18p+0) return 2;
  if (M_PI_4 != 0x1.921fb54442d18p-1) return 3;
  if (M_1_PI != 0x1.45f306dc9c883p-2) return 4;
  if (M_2_PI != 0x1.45f306dc9c883p-1) return 5;
  return 0;
}
