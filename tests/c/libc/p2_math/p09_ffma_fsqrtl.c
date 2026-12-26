/* ffma-l / fsqrt-l: C23 narrowing fma and sqrt, long double -> float. */
#define __STDC_WANT_IEC_60559_EXT__ 1
#include <fenv.h>
#include <math.h>
// FEATURES: libc.math.ffmal libc.math.fsqrtl
// EXIT: 0
int main(void) {
  if (ffmal(3.0L, 4.0L, 0.5L) != 12.5f) return 1;
  /* (1+2^-23)^2 - 1 = 2^-22 + 2^-46: ties to even -> 2^-22 */
  if (ffmal(0x1.000002p+0L, 0x1.000002p+0L, -1.0L) != 0x1p-22f) return 2;
  if (fsqrtl(2.0L) != 0x1.6a09e6p+0f) return 3;
  if (fsqrtl(4.0L) != 2.0f) return 4;
  if (!signbit(fsqrtl(-0.0L))) return 5;
  if (!isnan(fsqrtl(-1.0L))) return 6;
  if (!fetestexcept(FE_INVALID)) return 7;
  return 0;
}
