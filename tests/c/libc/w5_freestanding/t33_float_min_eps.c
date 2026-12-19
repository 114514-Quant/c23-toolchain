// FEATURES: libc.float.FLT_MIN libc.float.DBL_EPSILON libc.float.FLT_TRUE_MIN libc.float.LDBL_TRUE_MIN
// MODE: run
// C23 7.7p9-10: minimum normalized, epsilon, and minimum positive (subnormal) values; *_TRUE_MIN is new in C23.
// Minimum normalized, epsilon, and minimum positive (subnormal) values;
// *_TRUE_MIN is new in C23.
#include <float.h>
#include <stdint.h>

int main(void) {
  if (FLT_MIN != 0x1p-126F) return 1;
  if (DBL_MIN != 0x1p-1022) return 2;
  if (LDBL_MIN != 0x1p-16382L) return 3;
  if (FLT_EPSILON != 0x1p-23F) return 4;
  if (DBL_EPSILON != 0x1p-52) return 5;
  if (LDBL_EPSILON != 0x1p-63L) return 6;
  if (FLT_TRUE_MIN != 0x1p-149F) return 7;
  if (DBL_TRUE_MIN != 0x1p-1074) return 8;
  if (LDBL_TRUE_MIN != 0x1p-16445L) return 9;
  /* Subnormal minima: exact bit patterns. */
  uint32_t fbits;
  float f = FLT_TRUE_MIN;
  __builtin_memcpy(&fbits, &f, 4);
  if (fbits != 1u) return 10;
  uint64_t dbits;
  double d = DBL_TRUE_MIN;
  __builtin_memcpy(&dbits, &d, 8);
  if (dbits != 1ull) return 11;
  /* Ordering. */
  if (!(FLT_TRUE_MIN < FLT_MIN && FLT_MIN < 1.0F)) return 12;
  if (!(DBL_TRUE_MIN < DBL_MIN && DBL_MIN < 1.0)) return 13;
  return 0;
}
