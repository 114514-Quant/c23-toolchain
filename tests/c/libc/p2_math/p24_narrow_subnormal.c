/* Subnormal results of the narrowing operations: single rounding on the
   subnormal grid, after-rounding tininess for the flags. */
#define __STDC_WANT_IEC_60559_EXT__ 1
#include <fenv.h>
#include <math.h>
// FEATURES: libc.math.fadd libc.math.fmul libc.math.daddl
// EXIT: 0
int main(void) {
  volatile double a, b;
  volatile long double la, lb;

  /* exact subnormal sum: no flags */
  a = 0x1p-149; b = 0x1p-149;
  if (fadd(a, b) != 0x1p-148f) return 1;
  if (fetestexcept(FE_ALL_EXCEPT)) return 2;

  /* rounds up to the min subnormal: inexact; underflow per after-rounding
     tininess (the rounded result is subnormal and the operation inexact) */
  feclearexcept(FE_ALL_EXCEPT);
  a = 0x1p-150; b = 0x1p-160;
  if (fadd(a, b) != 0x1p-149f) return 3;
  if (fetestexcept(FE_UNDERFLOW | FE_INEXACT) != (FE_UNDERFLOW | FE_INEXACT)) return 3;

  /* half of the min subnormal ties to even -> 0 */
  feclearexcept(FE_ALL_EXCEPT);
  a = 0x1p-150; b = 0.5;                   /* 2^-151, half the min subnormal */
  if (fmul(a, b) != 0.0f) return 4;
  if (!fetestexcept(FE_UNDERFLOW | FE_INEXACT)) return 5;

  /* double precision: 2^-1074 grid, exact doubling */
  la = 0x1p-1074L; lb = 0x1p-1074L;
  if (daddl(la, lb) != 0x1p-1073) return 6;
  return 0;
}
