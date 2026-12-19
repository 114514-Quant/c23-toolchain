// FEATURES: libc.stdint.int_least8_t libc.stdint.INT_LEAST8_MIN libc.stdint.uint_least32_t
// MODE: run
#include <stdint.h>

int main(void) {
  /* Minimum-width types have at least the requested width. */
  if (sizeof(int_least8_t) < 1) return 1;
  if (sizeof(int_least16_t) < 2) return 2;
  if (sizeof(int_least32_t) < 4) return 3;
  if (sizeof(int_least64_t) < 8) return 4;
  if (sizeof(uint_least8_t) < 1) return 5;
  if (sizeof(uint_least16_t) < 2) return 6;
  if (sizeof(uint_least32_t) < 4) return 7;
  if (sizeof(uint_least64_t) < 8) return 8;
  /* On this target the least types are the exact-width types. */
  if (_Generic((int_least8_t)0, signed char: 1, default: 0) != 1) return 9;
  if (_Generic((int_least32_t)0, int: 1, default: 0) != 1) return 10;
  if (_Generic((uint_least64_t)0, unsigned long: 1, default: 0) != 1) return 11;
  /* They hold their limit values. */
  int_least8_t a = INT_LEAST8_MIN;
  if (a != -128) return 12;
  if (INT_LEAST8_MAX != 127) return 13;
  if (INT_LEAST16_MIN != -32768) return 14;
  if (INT_LEAST32_MAX != 2147483647) return 15;
  if (INT_LEAST64_MIN != (-9223372036854775807L - 1)) return 16;
  if (INT_LEAST64_MAX != 9223372036854775807L) return 17;
  if (UINT_LEAST8_MAX != 255) return 18;
  if (UINT_LEAST16_MAX != 65535) return 19;
  if (UINT_LEAST32_MAX != 4294967295U) return 20;
  if (UINT_LEAST64_MAX != 18446744073709551615UL) return 21;
  uint_least32_t u = UINT_LEAST32_MAX;
  if ((uint_least32_t)(u + 1) != 0) return 22;
  return 0;
}
