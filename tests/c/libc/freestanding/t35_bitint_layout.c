// FEATURES: lang.type.bitint libc.limits.BITINT_MAXWIDTH
// MODE: run
#include <limits.h>
#include <stdint.h>

int main(void) {
  /* Storage is the smallest of 1/2/4/8 bytes that fits the width. */
  if (sizeof(_BitInt(8)) != 1) return 1;
  if (sizeof(_BitInt(9)) != 2) return 2;
  if (sizeof(_BitInt(16)) != 2) return 3;
  if (sizeof(_BitInt(17)) != 4) return 4;
  if (sizeof(_BitInt(32)) != 4) return 5;
  if (sizeof(_BitInt(33)) != 8) return 6;
  if (sizeof(_BitInt(64)) != 8) return 7;
  /* Unsigned bit-precise integers. */
  if (sizeof(unsigned _BitInt(24)) != 4) return 8;
  /* Arithmetic and conversions. */
  _BitInt(64) a = 1;
  a <<= 62;
  if (a != (int64_t)1 << 62) return 9;
  _BitInt(12) b = 2000; /* in range: -2048 .. 2047 */
  if ((int)b != 2000) return 10;
  unsigned _BitInt(8) c = 250;
  if ((unsigned _BitInt(8))(c + 10) != 4) return 11;
  if ((_BitInt(64))INT64_MAX != INT64_MAX) return 12;
  return 0;
}
