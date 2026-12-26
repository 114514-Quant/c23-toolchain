// FEATURES: libc.stdint.INT32_WIDTH libc.stdint.UINTPTR_WIDTH libc.stdint.INTMAX_WIDTH libc.stdint.SIZE_WIDTH
// MODE: run
// C23 7.22.3: width macros of <stdint.h> (C23).
#include <stdint.h>

int main(void) {
  if (INT8_WIDTH != 8 || INT16_WIDTH != 16) return 1;
  if (INT32_WIDTH != 32 || INT64_WIDTH != 64) return 2;
  if (UINT8_WIDTH != 8 || UINT16_WIDTH != 16) return 3;
  if (UINT32_WIDTH != 32 || UINT64_WIDTH != 64) return 4;
  if (INT_LEAST8_WIDTH != 8 || INT_LEAST16_WIDTH != 16) return 5;
  if (INT_LEAST32_WIDTH != 32 || INT_LEAST64_WIDTH != 64) return 6;
  if (INT_FAST8_WIDTH != 8) return 7;
  if (INT_FAST16_WIDTH != 64 || INT_FAST32_WIDTH != 64) return 8;
  if (INT_FAST64_WIDTH != 64) return 9;
  if (INTPTR_WIDTH != 64 || UINTPTR_WIDTH != 64) return 10;
  if (INTMAX_WIDTH != 64 || UINTMAX_WIDTH != 64) return 11;
  if (PTRDIFF_WIDTH != 64) return 12;
  if (SIG_ATOMIC_WIDTH != 32) return 13;
  if (SIZE_WIDTH != 64) return 14;
  if (WCHAR_WIDTH != 32 || WINT_WIDTH != 32) return 15;
  return 0;
}
