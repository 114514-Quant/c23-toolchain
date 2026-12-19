// FEATURES: libc.stdint.INT8_MIN libc.stdint.INT64_MAX lang.type.int-conv
// MODE: run
#include <stdint.h>

int main(void) {
  if (INT8_MIN != -128) return 1;
  if (INT8_MAX != 127) return 2;
  if (INT16_MIN != -32768) return 3;
  if (INT16_MAX != 32767) return 4;
  if (INT32_MIN != (-2147483647 - 1)) return 5;
  if (INT32_MAX != 2147483647) return 6;
  if (INT64_MIN != (-9223372036854775807L - 1)) return 7;
  if (INT64_MAX != 9223372036854775807L) return 8;
  /* MIN/MAX pairs are 2^N-1 apart (computed without signed overflow). */
  if (INT8_MAX - INT8_MIN != 255) return 9;
  if (INT16_MAX - INT16_MIN != 65535) return 10;
  if ((uint32_t)INT32_MAX - (uint32_t)INT32_MIN != 4294967295U) return 11;
  if ((uint64_t)INT64_MAX - (uint64_t)INT64_MIN != 18446744073709551615UL) return 12;
  /* Values round-trip through the types. */
  int8_t a = INT8_MIN;
  if (a != INT8_MIN) return 13;
  int64_t b = INT64_MAX;
  if (b != INT64_MAX) return 14;
  if ((int64_t)(INT64_MIN + 1) != INT64_MIN + 1) return 15;
  return 0;
}
