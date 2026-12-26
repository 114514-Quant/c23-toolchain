// FEATURES: libc.stdint.int8_t libc.stdint.int32_t libc.stdint.int64_t libc.stdint.uint64_t
// MODE: run
// C23 7.22.1.1: exact-width integer types on x86_64 (LP64).
#include <stdint.h>

int main(void) {
  if (sizeof(int8_t) != 1 || sizeof(int16_t) != 2) return 1;
  if (sizeof(int32_t) != 4 || sizeof(int64_t) != 8) return 2;
  if (sizeof(uint8_t) != 1 || sizeof(uint16_t) != 2) return 3;
  if (sizeof(uint32_t) != 4 || sizeof(uint64_t) != 8) return 4;
  if (_Generic((int8_t)0, signed char: 1, default: 0) != 1) return 5;
  if (_Generic((int16_t)0, short: 1, default: 0) != 1) return 6;
  if (_Generic((int32_t)0, int: 1, default: 0) != 1) return 7;
  if (_Generic((int64_t)0, long: 1, default: 0) != 1) return 8;
  if (_Generic((uint8_t)0, unsigned char: 1, default: 0) != 1) return 9;
  if (_Generic((uint16_t)0, unsigned short: 1, default: 0) != 1) return 10;
  if (_Generic((uint32_t)0, unsigned int: 1, default: 0) != 1) return 11;
  if (_Generic((uint64_t)0, unsigned long: 1, default: 0) != 1) return 12;
  return 0;
}
