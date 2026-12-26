// FEATURES: lang.type.bitint lang.expr.bitwise lang.expr.shift
// MODE: run
// ORACLE: clang
// Bitwise and shift operators on unsigned _BitInt(20); shifts keep the
// _BitInt type and wrap mod 2^20.
#include <stdio.h>

int main(void) {
  unsigned _BitInt(20) u = 0x12345uwb;  // 74565
  printf("%u\n", (unsigned)(u & 0xFFuwb));    // 0x45 = 69
  printf("%u\n", (unsigned)(u | 0x80000uwb)); // 0x92345 = 598853
  printf("%u\n", (unsigned)(u ^ 0xFFFFuwb));  // 0x1DCBA = 122026
  printf("%u\n", (unsigned)(~u));             // 974010
  printf("%u\n", (unsigned)(u & 0xF0F0uwb));  // 0x2040 = 8256
  printf("%u\n", (unsigned)(u << 4));         // 1193040 mod 1048576 = 144464
  printf("%u\n", (unsigned)(u >> 4));         // 4660
  return 0;
}
