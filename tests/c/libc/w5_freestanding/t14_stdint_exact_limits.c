// FEATURES: libc.stdint.INT8_MIN libc.stdint.INT64_MAX libc.stdint.UINT64_MAX libc.stdint.int16_t
// MODE: run
// C23 7.22.2.1: limits of exact-width integer types.
#include <stdint.h>

int main(void) {
  if (INT8_MIN != -128 || INT8_MAX != 127) return 1;
  if (INT16_MIN != -32768 || INT16_MAX != 32767) return 2;
  if (INT32_MIN != -2147483648 || INT32_MAX != 2147483647) return 3;
  if (INT64_MIN != -9223372036854775807L - 1) return 4;
  if (INT64_MAX != 9223372036854775807L) return 5;
  if (UINT8_MAX != 255 || UINT16_MAX != 65535) return 6;
  if (UINT32_MAX != 4294967295U) return 7;
  if (UINT64_MAX != 18446744073709551615UL) return 8;
  /* Boundary arithmetic: unsigned wrap at MAX+1. */
  uint8_t u8 = UINT8_MAX;
  if ((uint8_t)(u8 + 1) != 0) return 9;
  if (u8 + 1 != 256) return 10; /* promoted, no wrap */
  return 0;
}
