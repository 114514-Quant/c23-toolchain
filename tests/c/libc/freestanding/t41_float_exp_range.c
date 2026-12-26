// FEATURES: libc.float.FLT_MIN_EXP libc.float.FLT_MAX_EXP libc.float.FLT_MIN_10_EXP libc.float.FLT_MAX_10_EXP
// MODE: run
#include <float.h>

int main(void) {
  if (FLT_MIN_EXP != -125) return 1;
  if (DBL_MIN_EXP != -1021) return 2;
  if (LDBL_MIN_EXP != -16381) return 3;
  if (FLT_MAX_EXP != 128) return 4;
  if (DBL_MAX_EXP != 1024) return 5;
  if (LDBL_MAX_EXP != 16384) return 6;
  if (FLT_MIN_10_EXP != -37) return 7;
  if (DBL_MIN_10_EXP != -307) return 8;
  if (LDBL_MIN_10_EXP != -4931) return 9;
  if (FLT_MAX_10_EXP != 38) return 10;
  if (DBL_MAX_10_EXP != 308) return 11;
  if (LDBL_MAX_10_EXP != 4932) return 12;
  /* FLT_RADIX^(MIN_EXP-1) is the minimum normalized value. */
  if (FLT_MIN != 0x1p-126f) return 13;
  if (DBL_MIN != 0x1p-1022) return 14;
  if (LDBL_MIN != 0x1p-16382L) return 15;
  return 0;
}
