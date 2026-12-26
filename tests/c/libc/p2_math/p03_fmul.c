/* fmul: C23 narrowing multiply, double -> float. */
#define __STDC_WANT_IEC_60559_EXT__ 1
#include <fenv.h>
#include <errno.h>
#include <math.h>
// FEATURES: libc.math.fmul
// EXIT: 0
int main(void) {
  volatile double a, b;

  a = 2.5; b = 1.5;
  if (fmul(a, b) != 3.75f) return 1;

  a = -0.0; b = 5.0;
  if (fmul(a, b) != 0.0f || !signbit(fmul(a, b))) return 2;

  a = 0x1.000001p+0; b = 1.0;              /* 1 + 2^-24: exact tie -> even */
  if (fmul(a, b) != 1.0f) return 3;
  if (!fetestexcept(FE_INEXACT)) return 4;

  feclearexcept(FE_ALL_EXCEPT);
  a = 0x1.000002p+0; b = 0x1.000002p+0;    /* (1+2^-23)^2 = 1+2^-22+2^-46 */
  if (fmul(a, b) != 0x1.000004p+0f) return 5;
  if (!fetestexcept(FE_INEXACT)) return 6;

  feclearexcept(FE_ALL_EXCEPT);
  errno = 0;
  a = 0x1.ffffffp127; b = 2.0;             /* overflow */
  if (fmul(a, b) != INFINITY) return 7;
  if (!fetestexcept(FE_OVERFLOW)) return 8;
  if (errno != ERANGE) return 9;

  feclearexcept(FE_ALL_EXCEPT);
  errno = 0;
  a = 1.0; b = 0x1p-160;                   /* underflow to zero */
  if (fmul(a, b) != 0.0f) return 10;
  if (!fetestexcept(FE_UNDERFLOW | FE_INEXACT)) return 11;
  if (errno != ERANGE) return 12;
  return 0;
}