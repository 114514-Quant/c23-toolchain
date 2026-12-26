/* fdiv: C23 narrowing divide, double -> float. */
#define __STDC_WANT_IEC_60559_EXT__ 1
#include <fenv.h>
#include <errno.h>
#include <math.h>
// FEATURES: libc.math.fdiv
// EXIT: 0
int main(void) {
  volatile double a, b;

  a = 7.5; b = 2.5;
  if (fdiv(a, b) != 3.0f) return 1;

  a = 1.0; b = 3.0;                        /* correctly rounded 1/3 */
  if (fdiv(1.0, 3.0) != 0x1.555556p-2f) return 2;

  feclearexcept(FE_ALL_EXCEPT);
  errno = 0;
  a = 1.0; b = 0.0;                        /* pole */
  if (fdiv(a, b) != INFINITY) return 3;
  if (!fetestexcept(FE_DIVBYZERO)) return 4;
  if (errno != ERANGE) return 5;

  a = -1.0; b = 0.0;
  if (fdiv(a, b) != -INFINITY) return 6;

  feclearexcept(FE_ALL_EXCEPT);
  errno = 0;
  a = 0.0; b = 0.0;                        /* 0/0: domain error */
  if (!isnan(fdiv(a, b))) return 7;
  if (!fetestexcept(FE_INVALID)) return 8;
  if (errno != EDOM) return 9;

  feclearexcept(FE_ALL_EXCEPT);
  if (fdiv(1.0, INFINITY) != 0.0f) return 10;
  if (fetestexcept(FE_ALL_EXCEPT)) return 11;
  return 0;
}
