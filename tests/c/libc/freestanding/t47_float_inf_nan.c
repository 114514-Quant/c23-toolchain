// FEATURES: libc.float.INFINITY libc.float.NAN libc.float.FLT_SNAN libc.float.DBL_SNAN libc.float.LDBL_SNAN lang.type.nan-inf
// MODE: run
#include <float.h>

int main(void) {
  /* INFINITY: positive infinity of type float. */
  if (!(INFINITY > FLT_MAX)) return 1;
  if (!(INFINITY == INFINITY)) return 2;
  if (!(INFINITY > 0)) return 3;
  if (_Generic(INFINITY, float: 1, default: 0) != 1) return 4;
  if (1.0f / INFINITY != 0.0f) return 5;
  if (-INFINITY + INFINITY == 0.0f ? 1 : 0) return 6; /* inf - inf is NaN */
  /* NAN: a quiet NaN of type float. */
  if (NAN == NAN) return 7;
  if (NAN == 0.0f) return 8;
  if (!(NAN != 0.0f)) return 9;
  if (_Generic(NAN, float: 1, default: 0) != 1) return 10;
  /* Signaling NaNs: unordered, compare unequal to everything. */
  if (FLT_SNAN == 0.0f) return 11;
  if (FLT_SNAN == FLT_SNAN) return 12;
  if (!(FLT_SNAN != 0.0f)) return 13;
  if (DBL_SNAN == 0.0) return 14;
  if (LDBL_SNAN == 0.0L) return 15;
  if (!(DBL_SNAN != DBL_SNAN)) return 16;
  if (!(LDBL_SNAN != LDBL_SNAN)) return 17;
  /* Usable as initializers of static objects. */
  static float sn = FLT_SNAN;
  static double dn = DBL_SNAN;
  static long double ln = LDBL_SNAN;
  if (sn == 0.0f || dn == 0.0 || ln == 0.0L) return 18;
  return 0;
}
