// FEATURES: libc.float.FLT_TRUE_MIN libc.float.DBL_TRUE_MIN libc.float.LDBL_TRUE_MIN libc.float.FLT_MIN
// MODE: run
#include <float.h>

int main(void) {
  /* Minimum positive values (subnormal): b^(emin - p). */
  if (FLT_TRUE_MIN != 0x1p-149f) return 1;
  if (DBL_TRUE_MIN != 0x1p-1074) return 2;
  if (LDBL_TRUE_MIN != 0x1p-16445L) return 3;
  /* Minimum normalized positive values. */
  if (FLT_MIN != 0x1p-126f) return 4;
  if (DBL_MIN != 0x1p-1022) return 5;
  if (LDBL_MIN != 0x1p-16382L) return 6;
  /* TRUE_MIN is positive and smaller than MIN. */
  if (!(FLT_TRUE_MIN > 0)) return 7;
  if (!(FLT_TRUE_MIN < FLT_MIN)) return 8;
  if (!(DBL_TRUE_MIN < DBL_MIN)) return 9;
  if (!(LDBL_TRUE_MIN < LDBL_MIN)) return 10;
  /* Types. */
  if (_Generic(FLT_TRUE_MIN, float: 1, default: 0) != 1) return 11;
  if (_Generic(DBL_TRUE_MIN, double: 1, default: 0) != 1) return 12;
  if (_Generic(LDBL_TRUE_MIN, long double: 1, default: 0) != 1) return 13;
  return 0;
}
