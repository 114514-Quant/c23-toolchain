/* fsqrt: C23 narrowing square root, double -> float. */
#define __STDC_WANT_IEC_60559_EXT__ 1
#include <fenv.h>
#include <errno.h>
#include <math.h>
// FEATURES: libc.math.fsqrt
// EXIT: 0
int main(void) {
  volatile double a;

  a = 4.0;
  if (fsqrt(a) != 2.0f) return 1;
  feclearexcept(FE_ALL_EXCEPT);
  if (fetestexcept(FE_ALL_EXCEPT)) return 2;

  a = 2.0;                                 /* correctly rounded sqrt(2) */
  if (fsqrt(a) != 0x1.6a09e6p+0f) return 3;

  a = 0x1p-160;
  if (fsqrt(a) != 0x1p-80f) return 4;      /* exact */

  feclearexcept(FE_ALL_EXCEPT);
  a = -0.0;
  if (fsqrt(a) != -0.0f || !signbit(fsqrt(a))) return 5;
  if (fetestexcept(FE_ALL_EXCEPT)) return 6;

  feclearexcept(FE_ALL_EXCEPT);
  errno = 0;
  a = -1.0;                                /* domain error */
  if (!isnan(fsqrt(a))) return 7;
  if (!fetestexcept(FE_INVALID)) return 8;
  if (errno != EDOM) return 9;

  a = INFINITY;
  if (fsqrt(a) != INFINITY) return 10;
  return 0;
}
