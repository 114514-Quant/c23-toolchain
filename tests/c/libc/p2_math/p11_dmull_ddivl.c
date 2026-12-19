/* dmull/ddivl: C23 narrowing multiply/divide, long double -> double. */
#define __STDC_WANT_IEC_60559_EXT__ 1
#include <fenv.h>
#include <errno.h>
#include <math.h>
// FEATURES: libc.math.dmull libc.math.ddivl
// EXIT: 0
int main(void) {
  volatile long double a, b;

  a = 0x1.000002p+0L; b = 0x1.0000000000001p+0L;
  /* exact product = 1 + 2^-23 + 2^-52 + 2^-75: single rounding to
     1 + 2^-23 + 2^-52 (the 2^-75 tail is below half an ulp) */
  if (dmull(a, b) != 0x1.0000020000001p+0) return 1;
  if (fetestexcept(FE_INEXACT) != FE_INEXACT) return 2;

  feclearexcept(FE_ALL_EXCEPT);
  a = 0x1.000002p+0L; b = 0x1.000002p+0L;
  /* (1+2^-23)^2 = 1 + 2^-22 + 2^-46, exactly representable in double */
  if (dmull(a, b) != 0x1.000004000004p+0) return 3;
  if (fetestexcept(FE_ALL_EXCEPT)) return 4;

  feclearexcept(FE_ALL_EXCEPT);
  if (ddivl(1.0L, 3.0L) != 0x1.5555555555555p-2) return 5;

  feclearexcept(FE_ALL_EXCEPT);
  errno = 0;
  if (ddivl(1.0L, 0.0L) != INFINITY) return 6;
  if (!fetestexcept(FE_DIVBYZERO)) return 7;
  if (errno != ERANGE) return 8;
  return 0;
}
