/* lgamma pole errors: lgamma(0), lgamma(-0), lgamma(-n) -> +inf, ERANGE. */
#include <fenv.h>
#include <errno.h>
#include <math.h>
// FEATURES: libc.math.lgamma libc.math.lgammaf libc.math.lgammal
// EXIT: 0
int main(void) {
  volatile double zero = 0.0, nzero = -0.0, nm1 = -1.0, nm2 = -2.0;

  errno = 0;
  feclearexcept(FE_ALL_EXCEPT);
  if (!isinf(lgamma(zero)) || lgamma(zero) < 0) return 1;
  if (errno != ERANGE) return 2;
  if (!fetestexcept(FE_DIVBYZERO)) return 3;

  errno = 0;
  if (!isinf(lgamma(nzero)) || lgamma(nzero) < 0) return 4;

  errno = 0;
  if (!isinf(lgamma(nm1)) || lgamma(nm1) < 0) return 5;
  if (errno != ERANGE) return 6;

  errno = 0;
  if (!isinf(lgamma(nm2))) return 7;
  if (errno != ERANGE) return 8;

  errno = 0;
  if (lgamma(1.0) != 0.0) return 9;
  if (errno) return 10;
  return 0;
}
