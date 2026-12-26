// FEATURES: libc.inttypes.PRIo8 libc.inttypes.PRIo16 libc.inttypes.PRIo32 libc.inttypes.PRIo64
// MODE: run
// EXIT: 0
// C23 7.8.1: PRIo* unsigned octal.
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  printf("%" PRIo8 "\n", (uint8_t)255);
  printf("%" PRIo16 "\n", (uint16_t)8);
  printf("%" PRIo32 "\n", (uint32_t)64u);
  printf("%" PRIo64 "\n", (uint64_t)511ull);
  return 0;
}
