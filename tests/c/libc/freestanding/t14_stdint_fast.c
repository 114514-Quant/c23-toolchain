// FEATURES: libc.stdint.int_fast8_t libc.stdint.INT_FAST32_MAX libc.stdint.uint_fast16_t
// MODE: run
#include <stdint.h>

int main(void) {
  /* Fast types have at least the requested width. */
  if (sizeof(int_fast8_t) < 1) return 1;
  if (sizeof(int_fast16_t) < 2) return 2;
  if (sizeof(int_fast32_t) < 4) return 3;
  if (sizeof(int_fast64_t) < 8) return 4;
  if (sizeof(uint_fast8_t) < 1) return 5;
  if (sizeof(uint_fast16_t) < 2) return 6;
  if (sizeof(uint_fast32_t) < 4) return 7;
  if (sizeof(uint_fast64_t) < 8) return 8;
  /* On this target: fast8 = signed char, fast16/32/64 = long. */
  if (_Generic((int_fast8_t)0, signed char: 1, default: 0) != 1) return 9;
  if (_Generic((int_fast16_t)0, long: 1, default: 0) != 1) return 10;
  if (_Generic((int_fast32_t)0, long: 1, default: 0) != 1) return 11;
  if (_Generic((int_fast64_t)0, long: 1, default: 0) != 1) return 12;
  if (_Generic((uint_fast16_t)0, unsigned long: 1, default: 0) != 1) return 13;
  /* Limits are representable in the types. */
  int_fast32_t a = INT_FAST32_MAX;
  if (a != 9223372036854775807L) return 14;
  if (INT_FAST8_MIN != -128) return 15;
  if (INT_FAST8_MAX != 127) return 16;
  if (INT_FAST16_MIN != (-9223372036854775807L - 1)) return 17;
  if (INT_FAST64_MAX != 9223372036854775807L) return 18;
  if (UINT_FAST8_MAX != 255) return 19;
  if (UINT_FAST16_MAX != 18446744073709551615UL) return 20;
  if (UINT_FAST32_MAX != 18446744073709551615UL) return 21;
  if (UINT_FAST64_MAX != 18446744073709551615UL) return 22;
  return 0;
}
