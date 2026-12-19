// FEATURES: libc.float.FLT_MAX libc.float.DBL_MAX libc.float.LDBL_MAX libc.float.FLT_NORM_MAX
// MODE: run
#include <float.h>

int main(void) {
  /* Maximum finite values: (2 - 2^(1-p)) * 2^(emax-1). */
  if (FLT_MAX != 0x1.fffffep+127f) return 1;
  if (DBL_MAX != 0x1.fffffffffffffp+1023) return 2;
  if (LDBL_MAX != 0x1.fffffffffffffffep+16383L) return 3;
  /* NORM_MAX equals MAX for this radix (no unnormalized numbers). */
  if (FLT_NORM_MAX != FLT_MAX) return 4;
  if (DBL_NORM_MAX != DBL_MAX) return 5;
  if (LDBL_NORM_MAX != LDBL_MAX) return 6;
  /* Ordering against nearby values. */
  if (!(FLT_MAX > 0x1.fffffcp+127f)) return 7;
  if (!(FLT_MAX < INFINITY)) return 8;
  if (!(DBL_MAX > 0x1.ffffffffffffep+1023)) return 9;
  if (!(LDBL_MAX > 0x1.fffffffffffffffep+16382L)) return 10;
  /* The macros have the right types. */
  if (_Generic(FLT_MAX, float: 1, default: 0) != 1) return 11;
  if (_Generic(DBL_MAX, double: 1, default: 0) != 1) return 12;
  if (_Generic(LDBL_MAX, long double: 1, default: 0) != 1) return 13;
  return 0;
}
