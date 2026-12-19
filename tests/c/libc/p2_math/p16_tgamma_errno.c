/* tgamma range/domain errors: pole at 0, overflow, invalid at negative ints. */
#include <fenv.h>
#include <errno.h>
#include <math.h>
// FEATURES: libc.math.tgamma
// EXIT: 0
int main(void) {
  volatile double zero = 0.0, nzero = -0.0, nm1 = -1.0, big = 200.0;

  errno = 0;
  feclearexcept(FE_ALL_EXCEPT);
  if (!isinf(tgamma(zero)) || tgamma(zero) < 0) return 1;   /* +inf pole */
  if (errno != ERANGE) return 2;
  if (!fetestexcept(FE_DIVBYZERO)) return 3;

  errno = 0;
  if (!isinf(tgamma(nzero)) || tgamma(nzero) > 0) return 4; /* -inf pole */

  errno = 0;
  feclearexcept(FE_ALL_EXCEPT);
  if (!isnan(tgamma(nm1))) return 5;                        /* -1: invalid */
  if (errno != EDOM) return 6;
  if (!fetestexcept(FE_INVALID)) return 7;

  errno = 0;
  if (!isinf(tgamma(big))) return 8;                        /* overflow */
  if (errno != ERANGE) return 9;

  errno = 0;
  if (tgamma(5.0) != 24.0) return 10;                       /* 4! */
  if (errno) return 11;
  return 0;
}
