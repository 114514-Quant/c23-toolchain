// FEATURES: libc.stdint.int8_t libc.stdint.int16_t libc.stdint.int32_t libc.stdint.int64_t lang.type.int-sizes
// MODE: run
#include <stdint.h>

int main(void) {
  if (sizeof(int8_t) != 1) return 1;
  if (sizeof(int16_t) != 2) return 2;
  if (sizeof(int32_t) != 4) return 3;
  if (sizeof(int64_t) != 8) return 4;
  if (sizeof(uint8_t) != 1) return 5;
  if (sizeof(uint16_t) != 2) return 6;
  if (sizeof(uint32_t) != 4) return 7;
  if (sizeof(uint64_t) != 8) return 8;
  /* The exact-width types are the fundamental types of the same width. */
  if (_Generic((int8_t)0, signed char: 1, default: 0) != 1) return 9;
  if (_Generic((int16_t)0, short: 1, default: 0) != 1) return 10;
  if (_Generic((int32_t)0, int: 1, default: 0) != 1) return 11;
  if (_Generic((int64_t)0, long: 1, default: 0) != 1) return 12;
  if (_Generic((uint8_t)0, unsigned char: 1, default: 0) != 1) return 13;
  if (_Generic((uint16_t)0, unsigned short: 1, default: 0) != 1) return 14;
  if (_Generic((uint32_t)0, unsigned int: 1, default: 0) != 1) return 15;
  if (_Generic((uint64_t)0, unsigned long: 1, default: 0) != 1) return 16;
  /* Exact widths, no padding bits. */
  if ((int8_t)-1 < 0 ? 0 : 1) return 17;
  if ((uint8_t)-1 != 255) return 18;
  return 0;
}
