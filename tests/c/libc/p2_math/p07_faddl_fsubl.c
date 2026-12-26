/* faddl/fsubl: C23 narrowing add/subtract, long double -> float. */
#define __STDC_WANT_IEC_60559_EXT__ 1
#include <fenv.h>
#include <errno.h>
#include <math.h>
// FEATURES: libc.math.faddl libc.math.fsubl
// EXIT: 0
int main(void) {
  volatile long double a, b;

  a = 1.0L; b = 0x1p-30L;                  /* rounds away in float */
  if (fsubl(a, b) != 1.0f) return 1;
  if (!fetestexcept(FE_INEXACT)) return 2;

  feclearexcept(FE_ALL_EXCEPT);
  a = 0x1p-150L; b = 0x1p-160L;            /* -> min subnormal 2^-149 */
  if (faddl(a, b) != 0x1p-149f) return 3;
  if (fetestexcept(FE_UNDERFLOW | FE_INEXACT) != (FE_UNDERFLOW | FE_INEXACT)) return 4;

  feclearexcept(FE_ALL_EXCEPT);
  errno = 0;
  a = 0x1.ffffffp127L; b = 0x1p120L;       /* overflow */
  if (faddl(a, b) != INFINITY) return 5;
  if (!fetestexcept(FE_OVERFLOW)) return 6;
  if (errno != ERANGE) return 7;

  feclearexcept(FE_ALL_EXCEPT);
  a = -0.0L; b = -0.0L;
  if (!signbit(faddl(a, b))) return 8;
  a = -0.0L; b = 0.0L;
  if (faddl(a, b) != 0.0f || signbit(faddl(a, b))) return 9;
  return 0;
}
