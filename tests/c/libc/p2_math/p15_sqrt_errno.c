/* sqrt domain error must set errno = EDOM and raise FE_INVALID. */
#include <fenv.h>
#include <errno.h>
#include <math.h>
// FEATURES: libc.math.sqrt libc.math.sqrtf libc.math.sqrtl
// EXIT: 0
int main(void) {
  volatile double d = -1.0;
  volatile float f = -1.0f;
  volatile long double l = -1.0L;
  volatile double dz = -0.0;

  errno = 0;
  feclearexcept(FE_ALL_EXCEPT);
  if (!isnan(sqrt(d))) return 1;
  if (errno != EDOM) return 2;
  if (!fetestexcept(FE_INVALID)) return 3;

  errno = 0;
  feclearexcept(FE_ALL_EXCEPT);
  if (!isnan(sqrtf(f))) return 4;
  if (errno != EDOM) return 5;
  if (!fetestexcept(FE_INVALID)) return 6;

  errno = 0;
  feclearexcept(FE_ALL_EXCEPT);
  if (!isnan(sqrtl(l))) return 7;
  if (errno != EDOM) return 8;
  if (!fetestexcept(FE_INVALID)) return 9;

  errno = 0;
  feclearexcept(FE_ALL_EXCEPT);
  if (sqrt(dz) != -0.0 || !signbit(sqrt(dz))) return 10;
  if (errno) return 11;
  if (fetestexcept(FE_ALL_EXCEPT)) return 12;
  return 0;
}
