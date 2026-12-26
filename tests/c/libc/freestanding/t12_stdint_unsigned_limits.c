// FEATURES: libc.stdint.UINT64_MAX lang.type.unsigned-wrap
// MODE: run
#include <stdint.h>

int main(void) {
  if (UINT8_MAX != 255) return 1;
  if (UINT16_MAX != 65535) return 2;
  if (UINT32_MAX != 4294967295U) return 3;
  if (UINT64_MAX != 18446744073709551615UL) return 4;
  /* Unsigned arithmetic wraps modulo 2^N (defined behavior). */
  uint8_t a = UINT8_MAX;
  if ((uint8_t)(a + 1) != 0) return 5;
  if ((uint8_t)(a + 2) != 1) return 6;
  uint16_t b = 0;
  if ((uint16_t)(b - 1) != 65535) return 7;
  uint32_t c = UINT32_MAX;
  if ((uint32_t)(c * 2u) != 4294967294U) return 8;
  uint64_t d = UINT64_MAX;
  if ((uint64_t)(d + 1) != 0) return 9;
  if ((uint64_t)(d ^ d) != 0) return 10;
  if ((uint64_t)(d >> 63) != 1) return 11;
  /* MAX == 2^N - 1. */
  if (UINT64_MAX / 2 != (1UL << 63) - 1) return 12;
  return 0;
}
