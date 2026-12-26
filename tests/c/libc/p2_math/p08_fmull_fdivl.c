/* fmull/fdivl: C23 narrowing multiply/divide, long double -> float. */
#define __STDC_WANT_IEC_60559_EXT__ 1
#include <fenv.h>
#include <errno.h>
#include <math.h>
// FEATURES: libc.math.fmull libc.math.fdivl
// EXIT: 0
int main(void) {
  volatile long double a, b;

  a = 0x1.000001p+0L; b = 1.0L;            /* 1 + 2^-24: exact tie -> even */
  if (fmull(a, b) != 1.0f) return 1;
  if (!fetestexcept(FE_INEXACT)) return 2;

  feclearexcept(FE_ALL_EXCEPT);
  a = 2.5L; b = 1.5L;
  if (fmull(a, b) != 3.75f) return 3;

  a = 1.0L; b = 3.0L;                      /* correctly rounded 1/3 */
  if (fdivl(1.0L, 3.0L) != 0x1.555556p-2f) return 4;

  feclearexcept(FE_ALL_EXCEPT);
  errno = 0;
  a = 1.0L; b = 0.0L;                      /* pole */
  if (fdivl(a, b) != INFINITY) return 5;
  if (!fetestexcept(FE_DIVBYZERO)) return 6;
  if (errno != ERANGE) return 7;
  return 0;
}
