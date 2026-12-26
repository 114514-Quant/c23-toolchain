/* fadd: C23 7.12.14 narrowing add, double -> float.
   Expected values verified with exact rational arithmetic (Python
   fractions, round-half-even to 24 bits). */
#define __STDC_WANT_IEC_60559_EXT__ 1
#include <fenv.h>
#include <errno.h>
#include <math.h>
// FEATURES: libc.math.fadd
// EXIT: 0
int main(void) {
  volatile double a, b;
  volatile float r;

  a = 1.5; b = 2.25;
  if (fadd(a, b) != 3.75f) return 1;

  a = 1.0; b = 0x1p-23;                    /* exactly representable */
  if (fadd(a, b) != 0x1.000002p+0f) return 2;
  feclearexcept(FE_ALL_EXCEPT);
  if (fetestexcept(FE_ALL_EXCEPT)) return 3;

  feclearexcept(FE_ALL_EXCEPT);
  a = 1.0; b = 0x1p-24;                    /* exact tie -> round to even */
  if (fadd(a, b) != 1.0f) return 4;
  if (fetestexcept(FE_INEXACT) != FE_INEXACT) return 5;

  feclearexcept(FE_ALL_EXCEPT);
  a = 1.0; b = 0x1p-24 + 0x1p-50;          /* above tie: single rounding gives 1+2^-23 */
  if (fadd(a, b) != 0x1.000002p+0f) return 6;
  if (fetestexcept(FE_INEXACT) != FE_INEXACT) return 7;

  feclearexcept(FE_ALL_EXCEPT);
  a = 0x1p-150; b = 0x1p-160;              /* rounds up to min subnormal 2^-149 */
  if (fadd(a, b) != 0x1p-149f) return 8;
  /* underflow: whether errno acquires ERANGE is implementation-defined
     (C23 7.12.1p6), so only the floating-point flags are checked here */
  if (fetestexcept(FE_UNDERFLOW | FE_INEXACT) != (FE_UNDERFLOW | FE_INEXACT)) return 9;

  feclearexcept(FE_ALL_EXCEPT);
  errno = 0;
  a = 0x1.fffffep127; b = 0x1p120;         /* overflow */
  if (fadd(a, b) != INFINITY) return 10;
  if (!fetestexcept(FE_OVERFLOW)) return 11;
  if (errno != ERANGE) return 12;

  a = -0.0; b = 0.0;
  if (fadd(a, b) != 0.0f || signbit(fadd(a, b))) return 13;
  a = -0.0; b = -0.0;
  if (!signbit(fadd(a, b))) return 14;
  return 0;
}