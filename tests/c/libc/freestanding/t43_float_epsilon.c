// FEATURES: libc.float.FLT_EPSILON libc.float.DBL_EPSILON libc.float.LDBL_EPSILON
// MODE: run
#include <float.h>

int main(void) {
  /* EPSILON = b^(1-p): the gap between 1 and the next representable value. */
  if (FLT_EPSILON != 0x1p-23f) return 1;
  if (DBL_EPSILON != 0x1p-52) return 2;
  if (LDBL_EPSILON != 0x1p-63L) return 3;
  /* 1 + EPSILON is the next value after 1; half the gap rounds down to 1. */
  if (1.0f + FLT_EPSILON != 0x1.000002p+0f) return 4;
  if (1.0f + FLT_EPSILON / 2 != 1.0f) return 5;
  if (1.0 + DBL_EPSILON / 2 != 1.0) return 6;
  if (1.0L + LDBL_EPSILON / 2 != 1.0L) return 7;
  /* Types. */
  if (_Generic(FLT_EPSILON, float: 1, default: 0) != 1) return 8;
  if (_Generic(LDBL_EPSILON, long double: 1, default: 0) != 1) return 9;
  return 0;
}
