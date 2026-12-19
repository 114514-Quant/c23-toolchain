// FEATURES: libc.float.FLT_MANT_DIG libc.float.DBL_MANT_DIG libc.float.LDBL_MANT_DIG libc.float.DECIMAL_DIG
// MODE: run
// C23 7.7p3-4: precision of the floating types (IEEE binary32/binary64, x87
// 80-bit extended long double).
#include <float.h>

int main(void) {
  if (FLT_RADIX != 2) return 1;
  if (FLT_MANT_DIG != 24) return 2;
  if (DBL_MANT_DIG != 53) return 3;
  if (LDBL_MANT_DIG != 64) return 4;
  if (FLT_DIG != 6 || DBL_DIG != 15) return 5;
  if (LDBL_DIG != 18) return 6;
  if (FLT_DECIMAL_DIG != 9) return 7;
  if (DBL_DECIMAL_DIG != 17) return 8;
  if (LDBL_DECIMAL_DIG != 21) return 9;
  if (DECIMAL_DIG != LDBL_DECIMAL_DIG) return 10;
  return 0;
}
