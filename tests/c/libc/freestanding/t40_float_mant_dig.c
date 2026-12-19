// FEATURES: libc.float.FLT_RADIX libc.float.FLT_MANT_DIG libc.float.DBL_MANT_DIG libc.float.LDBL_MANT_DIG
// MODE: run
#include <float.h>

int main(void) {
  if (FLT_RADIX != 2) return 1;
  if (FLT_MANT_DIG != 24) return 2;
  if (DBL_MANT_DIG != 53) return 3;
  if (LDBL_MANT_DIG != 64) return 4;
  /* p is the number of significand bits: 1 + 2^-p is the next value after 1,
     1 + 2^-p/2 rounds back to 1 (round to nearest, ties to even). */
  if (!(1.0f + 0x1p-23f > 1.0f)) return 5;
  if (1.0f + 0x1p-24f != 1.0f) return 6;
  if (!(1.0 + 0x1p-52 > 1.0)) return 7;
  if (1.0 + 0x1p-53 != 1.0) return 8;
  if (!(1.0L + 0x1p-63L > 1.0L)) return 9;
  if (1.0L + 0x1p-64L != 1.0L) return 10;
  return 0;
}
