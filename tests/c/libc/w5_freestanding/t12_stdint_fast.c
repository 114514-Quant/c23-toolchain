// FEATURES: libc.stdint.int_fast8_t libc.stdint.int_fast16_t libc.stdint.uint_fast32_t libc.stdint.int_fast64_t
// MODE: run
// C23 7.22.1.3: fastest minimum-width integer types.  x86_64 glibc-compatible
// layout: int_fast8 = signed char, int_fast16/32/64 = long (8 bytes).
#include <stdint.h>

int main(void) {
  if (sizeof(int_fast8_t) != 1) return 1;
  if (sizeof(int_fast16_t) != 8 || sizeof(int_fast32_t) != 8) return 2;
  if (sizeof(int_fast64_t) != 8) return 3;
  if (sizeof(uint_fast8_t) != 1) return 4;
  if (sizeof(uint_fast16_t) != 8 || sizeof(uint_fast32_t) != 8) return 5;
  if (sizeof(uint_fast64_t) != 8) return 6;
  if (_Generic((int_fast8_t)0, signed char: 1, default: 0) != 1) return 7;
  if (_Generic((int_fast16_t)0, long: 1, default: 0) != 1) return 8;
  if (_Generic((uint_fast8_t)0, unsigned char: 1, default: 0) != 1) return 9;
  if (_Generic((uint_fast64_t)0, unsigned long: 1, default: 0) != 1) return 10;
  return 0;
}
