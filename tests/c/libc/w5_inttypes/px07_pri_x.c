// FEATURES: libc.inttypes.PRIx8 libc.inttypes.PRIx16 libc.inttypes.PRIx32 libc.inttypes.PRIx64 libc.inttypes.PRIxMAX libc.inttypes.PRIX64
// MODE: run
// EXIT: 0
// C23 7.8.1: PRIx* lowercase and PRIX* uppercase hex.
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  printf("%" PRIx8 "\n", (uint8_t)0xab);
  printf("%" PRIx16 "\n", (uint16_t)0xbeef);
  printf("%" PRIx32 "\n", (uint32_t)0xdeadbeefu);
  printf("%" PRIx64 "\n", (uint64_t)0x0123456789abcdefull);
  printf("%" PRIxMAX "\n", (uintmax_t)0xffffffffffffffffull);
  printf("%" PRIX64 "\n", (uint64_t)0x0123456789abcdefull);
  return 0;
}
