// FEATURES: libc.inttypes.PRIu8 libc.inttypes.PRIu16 libc.inttypes.PRIu32 libc.inttypes.PRIu64 libc.inttypes.PRIuMAX
// MODE: run
// EXIT: 0
// C23 7.8.1: PRIu* prints unsigned exact/greatest-width values.
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  printf("%" PRIu8 "\n", (uint8_t)255);
  printf("%" PRIu8 "\n", (uint8_t)0);
  printf("%" PRIu64 "\n", (uint64_t)18446744073709551615ull);
  printf("%" PRIuMAX "\n", (uintmax_t)1234567890123456789ull);
  return 0;
}
