// FEATURES: libc.stdint.INT8_C libc.stdint.INT64_C libc.stdint.UINT64_C libc.stdint.INTMAX_C libc.stdint.UINTMAX_C
// MODE: run
#include <stdint.h>

int main(void) {
  /* Value correctness. */
  if (INT8_C(5) != 5) return 1;
  if (INT16_C(-300) != -300) return 2;
  if (INT32_C(100000) != 100000) return 3;
  if (INT64_C(-5) != -5L) return 4;
  if (UINT8_C(200) != 200) return 5;
  if (UINT16_C(60000) != 60000) return 6;
  if (UINT32_C(4000000000) != 4000000000u) return 7;
  if (UINT64_C(5) != 5UL) return 8;
  if (INTMAX_C(-7) != -7L) return 9;
  if (UINTMAX_C(9) != 9UL) return 10;
  /* Type correctness after integer promotions. */
  if (_Generic(INT64_C(0), long: 1, default: 0) != 1) return 11;
  if (_Generic(UINT64_C(0), unsigned long: 1, default: 0) != 1) return 12;
  if (_Generic(INTMAX_C(0), long: 1, default: 0) != 1) return 13;
  if (_Generic(UINTMAX_C(0), unsigned long: 1, default: 0) != 1) return 14;
  if (_Generic(INT8_C(0), int: 1, default: 0) != 1) return 15;
  if (_Generic(UINT32_C(0), unsigned int: 1, default: 0) != 1) return 16;
  /* Usable in constant expressions. */
  static int arr[INT16_C(3)];
  if (sizeof(arr) / sizeof(arr[0]) != 3) return 17;
  if (UINT64_C(1) << 63 == 0) return 18;
  return 0;
}
