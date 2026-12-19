/* fsub: C23 narrowing subtract, double -> float. */
#define __STDC_WANT_IEC_60559_EXT__ 1
#include <fenv.h>
#include <errno.h>
#include <math.h>
// FEATURES: libc.math.fsub
// EXIT: 0
int main(void) {
  volatile double a, b;

  a = 2.5; b = 1.25;
  if (fsub(a, b) != 1.25f) return 1;

  a = 1.0; b = 0x1p-25;                    /* tie -> even (1.0) */
  if (fsub(a, b) != 1.0f) return 2;
  if (!fetestexcept(FE_INEXACT)) return 3;

  feclearexcept(FE_ALL_EXCEPT);
  a = 0.0; b = -0.0;
  if (fsub(a, b) != 0.0f || signbit(fsub(a, b))) return 4;
  a = -0.0; b = 0.0;
  if (!signbit(fsub(a, b))) return 5;      /* -0 - +0 = -0 */
  a = -0.0; b = -0.0;
  if (fsub(a, b) != 0.0f || signbit(fsub(a, b))) return 6;

  feclearexcept(FE_ALL_EXCEPT);
  errno = 0;
  a = 0.0; b = 0x1p-160;                   /* underflow to -0 */
  if (fsub(a, b) != 0.0f || !signbit(fsub(a, b))) return 7;
  if (!fetestexcept(FE_UNDERFLOW | FE_INEXACT)) return 8;
  if (errno != ERANGE) return 9;

  feclearexcept(FE_ALL_EXCEPT);
  errno = 0;
  a = 0x1.fffffep127; b = -0x1p120;        /* overflow */
  if (fsub(a, b) != INFINITY) return 10;
  if (!fetestexcept(FE_OVERFLOW)) return 11;
  return 0;
}