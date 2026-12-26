/* dfmal/dsqrtl: C23 narrowing fma and sqrt, long double -> double. */
#define __STDC_WANT_IEC_60559_EXT__ 1
#include <fenv.h>
#include <math.h>
// FEATURES: libc.math.dfmal libc.math.dsqrtl
// EXIT: 0
int main(void) {
  volatile long double a, b, c;

  a = 2.0L; b = 3.0L; c = 0.5L;
  if (dfmal(a, b, c) != 6.5) return 1;
  /* (1+2^-23)^2 - 1 = 2^-22 + 2^-46, exact in double */
  if (dfmal(0x1.000002p+0L, 0x1.000002p+0L, -1.0L) != 0x1p-22 + 0x1p-46) return 2;
  if (dsqrtl(2.0L) != 0x1.6a09e667f3bcdp+0) return 3;
  if (dsqrtl(4.0L) != 2.0) return 4;
  if (!signbit(dsqrtl(-0.0L))) return 5;
  if (!isnan(dsqrtl(-1.0L))) return 6;
  if (!fetestexcept(FE_INVALID)) return 7;
  return 0;
}
