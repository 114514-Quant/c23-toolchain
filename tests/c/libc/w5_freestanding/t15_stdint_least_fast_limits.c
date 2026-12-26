// FEATURES: libc.stdint.INT_LEAST8_MIN libc.stdint.INT_FAST32_MAX libc.stdint.int_least64_t libc.stdint.int_fast8_t
// MODE: run
// C23 7.22.2: least/fast limits mirror the exact-width limits.
#include <stdint.h>
int main(void) {
  if (INT_LEAST8_MIN != -128 || INT_LEAST8_MAX != 127) return 1;
  if (INT_LEAST16_MIN != -32768 || INT_LEAST16_MAX != 32767) return 2;
  if (INT_LEAST32_MIN != -2147483648 || INT_LEAST32_MAX != 2147483647) return 3;
  if (INT_LEAST64_MIN != INT64_MIN || INT_LEAST64_MAX != INT64_MAX) return 4;
  if (UINT_LEAST8_MAX != 255 || UINT_LEAST16_MAX != 65535) return 5;
  if (UINT_LEAST32_MAX != 4294967295U) return 6;
  if (UINT_LEAST64_MAX != UINT64_MAX) return 7;
  if (INT_FAST8_MIN != -128 || INT_FAST8_MAX != 127) return 8;
  if (INT_FAST16_MIN != INT64_MIN || INT_FAST16_MAX != INT64_MAX) return 9;
  if (INT_FAST32_MIN != INT64_MIN || INT_FAST32_MAX != INT64_MAX) return 10;
  if (INT_FAST64_MAX != INT64_MAX) return 11;
  if (UINT_FAST8_MAX != 255) return 12;
  if (UINT_FAST16_MAX != UINT64_MAX || UINT_FAST32_MAX != UINT64_MAX) return 13;
  if (UINT_FAST64_MAX != UINT64_MAX) return 14;
  return 0;
}
