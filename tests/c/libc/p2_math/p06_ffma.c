/* ffma: C23 narrowing fused multiply-add, double -> float.
   The exact product a*b+c is rounded once, so no double-rounding can occur. */
#define __STDC_WANT_IEC_60559_EXT__ 1
#include <fenv.h>
#include <math.h>
// FEATURES: libc.math.ffma
// EXIT: 0
int main(void) {
  volatile double a, b, c;

  a = 3.0; b = 4.0; c = 0.5;
  if (ffma(a, b, c) != 12.5f) return 1;

  /* (1+2^-23)^2 - 1 = 2^-22 + 2^-46: exact tie -> even -> 2^-22 */
  if (ffma(0x1.000002p+0, 0x1.000002p+0, -1.0) != 0x1p-22f) return 2;

  /* 1 + 2^-200: the product is absorbed, single rounding to 1.0 */
  if (ffma(0x1p-100, 0x1p-100, 1.0) != 1.0f) return 3;

  /* 2^-22 + 2^-46 must not be double-rounded through a double product */
  if (ffma(0x1.000002p+0, 0x1.000002p+0, 0.0) != 0x1.000004p+0f) return 4;

  a = 0x1.fffffep127; b = 2.0; c = -1e30;  /* overflow */
  if (ffma(a, b, c) != INFINITY) return 5;
  if (!fetestexcept(FE_OVERFLOW)) return 6;
  return 0;
}
