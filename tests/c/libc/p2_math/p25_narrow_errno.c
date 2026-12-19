/* errno = ERANGE consistency across the narrowing entry points. */
#define __STDC_WANT_IEC_60559_EXT__ 1
#include <errno.h>
#include <fenv.h>
#include <math.h>
// FEATURES: libc.math.fadd libc.math.fmul libc.math.fdiv libc.math.daddl libc.math.dmull
// EXIT: 0
int main(void) {
  volatile double a, b;
  volatile long double la, lb;

  errno = 0;
  a = 0x1.fffffep127; b = 0x1p120;
  if (fadd(a, b) != INFINITY) return 1;
  if (errno != ERANGE) return 2;

  errno = 0;
  a = 0x1p-160; b = 0x1p-20;               /* 2^-180 -> 0, inexact */
  if (fmul(a, b) != 0.0f) return 3;
  if (errno != ERANGE) return 4;

  errno = 0;
  a = 1.0; b = 0.0;
  if (fdiv(a, b) != INFINITY) return 5;
  if (errno != ERANGE) return 6;

  errno = 0;
  la = 0x1.fffffffffffffp1023L; lb = 0x1.fffffffffffffp1023L;
  if (daddl(la, lb) != INFINITY) return 7;
  if (errno != ERANGE) return 8;

  errno = 0;
  la = 0x1p-1080L; lb = 0.5L;
  if (dmull(la, lb) != 0.0) return 9;
  if (errno != ERANGE) return 10;
  return 0;
}
