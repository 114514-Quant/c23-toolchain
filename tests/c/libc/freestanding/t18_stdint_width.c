// FEATURES: libc.stdint.INT32_WIDTH libc.stdint.UINTPTR_WIDTH libc.stdint.INTMAX_WIDTH libc.stdint.SIZE_WIDTH
// MODE: run
#include <stdint.h>
#include <limits.h>

int main(void) {
  /* Exact-width type widths. */
  if (INT8_WIDTH != 8) return 1;
  if (INT16_WIDTH != 16) return 2;
  if (INT32_WIDTH != 32) return 3;
  if (INT64_WIDTH != 64) return 4;
  if (UINT8_WIDTH != 8) return 5;
  if (UINT16_WIDTH != 16) return 6;
  if (UINT32_WIDTH != 32) return 7;
  if (UINT64_WIDTH != 64) return 8;
  /* Minimum-width type widths. */
  if (INT_LEAST8_WIDTH != 8) return 9;
  if (INT_LEAST16_WIDTH != 16) return 10;
  if (INT_LEAST32_WIDTH != 32) return 11;
  if (INT_LEAST64_WIDTH != 64) return 12;
  if (UINT_LEAST8_WIDTH != 8) return 13;
  if (UINT_LEAST16_WIDTH != 16) return 14;
  if (UINT_LEAST32_WIDTH != 32) return 15;
  if (UINT_LEAST64_WIDTH != 64) return 16;
  /* Fastest type widths (fast16/32/64 are 64-bit long here). */
  if (INT_FAST8_WIDTH != 8) return 17;
  if (INT_FAST16_WIDTH != 64) return 18;
  if (INT_FAST32_WIDTH != 64) return 19;
  if (INT_FAST64_WIDTH != 64) return 20;
  if (UINT_FAST8_WIDTH != 8) return 21;
  if (UINT_FAST16_WIDTH != 64) return 22;
  if (UINT_FAST32_WIDTH != 64) return 23;
  if (UINT_FAST64_WIDTH != 64) return 24;
  /* Pointer and greatest-width types. */
  if (INTPTR_WIDTH != 64) return 25;
  if (UINTPTR_WIDTH != 64) return 26;
  if (INTMAX_WIDTH != 64) return 27;
  if (UINTMAX_WIDTH != 64) return 28;
  /* Other integer types. */
  if (PTRDIFF_WIDTH != 64) return 29;
  if (SIG_ATOMIC_WIDTH != 32) return 30;
  if (SIZE_WIDTH != 64) return 31;
  if (WCHAR_WIDTH != 32) return 32;
  if (WINT_WIDTH != 32) return 33;
  /* Width agrees with sizeof for the exact types. */
  if (INT32_WIDTH != sizeof(int32_t) * CHAR_BIT) return 34;
  if (UINT64_WIDTH != sizeof(uint64_t) * CHAR_BIT) return 35;
  /* Widths are usable in #if-style constant expressions. */
  static int w[INT8_WIDTH / 8];
  if (sizeof(w) / sizeof(w[0]) != 1) return 36;
  return 0;
}
