/* No-double-rounding spot checks: results that differ if the exact value is
   rounded twice (e.g. through a double) instead of once. */
#define __STDC_WANT_IEC_60559_EXT__ 1
#include <math.h>
// FEATURES: libc.math.fadd libc.math.daddl
int main(void) {
  volatile double a;
  volatile long double la, lb;

  /* 1 + 2^-24 + 2^-50: single rounding -> 1+2^-23; double rounding -> 1.0 */
  a = 0x1p-24 + 0x1p-50;
  if (fadd(1.0, a) != 0x1.000002p+0f) return 1;

  /* 1 + 2^-53 + 2^-100 as long doubles: single rounding -> 1+2^-52 */
  la = 1.0L + 0x1p-53L;
  lb = 0x1p-53L + 0x1p-100L;
  if (daddl(la, lb) != 0x1.0000000000001p+0) return 2;

  /* 1 + 2^-53: exact tie -> even -> 1.0 */
  la = 0x1p-53L;
  if (daddl(1.0L, la) != 1.0) return 3;

  /* 1 + 1.5*2^-53: above tie -> 1+2^-52 */
  la = 1.5L * 0x1p-53L;
  if (daddl(1.0L, la) != 0x1.0000000000001p+0) return 4;
  return 0;
}
