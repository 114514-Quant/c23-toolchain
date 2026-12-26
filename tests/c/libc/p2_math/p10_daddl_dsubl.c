/* daddl/dsubl: C23 narrowing add/subtract, long double -> double. */
#define __STDC_WANT_IEC_60559_EXT__ 1
#include <fenv.h>
#include <errno.h>
#include <math.h>
// FEATURES: libc.math.daddl libc.math.dsubl
// EXIT: 0
int main(void) {
  volatile long double a, b;

  a = 1.0L; b = 0x1p-52L;                  /* exactly representable */
  if (daddl(a, b) != 0x1.0000000000001p+0) return 1;
  if (fetestexcept(FE_ALL_EXCEPT)) return 2;

  feclearexcept(FE_ALL_EXCEPT);
  a = 1.0L; b = 0x1p-53L;                  /* exact tie -> even */
  if (daddl(a, b) != 1.0) return 2;
  if (!fetestexcept(FE_INEXACT)) return 3;

  feclearexcept(FE_ALL_EXCEPT);
  a = 1.0L; b = 0x1.8p-53L;                /* above tie -> 1+2^-52 */
  if (daddl(a, b) != 0x1.0000000000001p+0) return 4;

  a = 2.0L; b = 0x1p-60L;
  if (dsubl(a, b) != 2.0) return 5;
  if (!fetestexcept(FE_INEXACT)) return 6;

  feclearexcept(FE_ALL_EXCEPT);
  errno = 0;
  a = 0x1.fffffffffffffp1023L; b = 0x1.fffffffffffffp1023L;
  if (daddl(a, b) != INFINITY) return 7;
  if (!fetestexcept(FE_OVERFLOW)) return 8;
  if (errno != ERANGE) return 9;
  return 0;
}
