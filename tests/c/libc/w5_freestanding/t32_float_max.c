// FEATURES: libc.float.FLT_MAX libc.float.DBL_MAX libc.float.LDBL_MAX libc.float.FLT_NORM_MAX
// MODE: run
/* maximum finite values; *_NORM_MAX is new in C23.  For IEEE binary
   formats the maximum finite value is normalized, so *_NORM_MAX == *_MAX. */
#include <float.h>
#include <stdint.h>

int main(void) {
  if (FLT_MAX != 0x1.fffffep+127F) return 1;
  if (DBL_MAX != 0x1.fffffffffffffp+1023) return 2;
  if (LDBL_MAX != 0x1.fffffffffffffffep+16383L) return 3;
  if (FLT_NORM_MAX != FLT_MAX) return 4;
  if (DBL_NORM_MAX != DBL_MAX) return 5;
  /* Bit-level check of the IEEE binary32/binary64 maxima. */
  uint32_t fbits;
  float f = FLT_MAX;
  __builtin_memcpy(&fbits, &f, 4);
  if (fbits != 0x7f7fffffu) return 6;
  uint64_t dbits;
  double d = DBL_MAX;
  __builtin_memcpy(&dbits, &d, 8);
  if (dbits != 0x7fefffffffffffffull) return 7;
  /* Overflow to +inf. */
  if (FLT_MAX * 2.0F != __builtin_inff()) return 8;
  if (DBL_MAX * 2.0 != __builtin_inf()) return 9;
  return 0;
}
