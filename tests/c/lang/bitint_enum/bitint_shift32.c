// FEATURES: lang.type.bitint lang.expr.shift
// MODE: run
// ORACLE: clang
// Shifts on unsigned _BitInt(32): the shift happens in the _BitInt type
// (no promotion), so results wrap mod 2^32.
#include <stdio.h>

int main(void) {
  unsigned _BitInt(32) one = 1;
  printf("%u\n", (unsigned)(one << 31));       // 2147483648
  printf("%u\n", (unsigned)((one << 31) >> 31)); // 1
  unsigned _BitInt(32) x = 0xF0000000uwb;
  printf("%u\n", (unsigned)(x >> 28));        // 15
  unsigned _BitInt(32) y = 0xDEADBEEFuwb;
  printf("%u\n", (unsigned)(y >> 16));        // 0xDEAD = 57005
  unsigned _BitInt(32) k = 4096;
  printf("%u\n", (unsigned)(k << 20));        // 2^32 mod 2^32 = 0
  unsigned _BitInt(32) z = 0x12345678uwb;
  printf("%u\n", (unsigned)(z >> 4));         // 0x1234567 = 19088743
  printf("%d\n", (int)sizeof(one << 3));      // stays 4 bytes
  return 0;
}
