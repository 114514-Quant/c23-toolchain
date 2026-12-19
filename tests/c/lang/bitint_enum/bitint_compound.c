// FEATURES: lang.type.bitint lang.expr.compound-assign
// MODE: run
// ORACLE: clang
// All compound assignment operators on unsigned _BitInt(16); the arithmetic
// happens in the usual converted type and the result wraps mod 2^16 when
// stored back.
#include <stdio.h>

int main(void) {
  unsigned _BitInt(16) u = 60000;
  u += 10000;  printf("%u\n", (unsigned)u);  // 70000 mod 65536 = 4464
  u -= 5000;   printf("%u\n", (unsigned)u);  // 65000
  u *= 3;      printf("%u\n", (unsigned)u);  // 195000 mod 65536 = 63928
  u /= 7;      printf("%u\n", (unsigned)u);  // 9132
  u %= 1000;   printf("%u\n", (unsigned)u);  // 132
  u <<= 4;     printf("%u\n", (unsigned)u);  // 2112
  u >>= 2;     printf("%u\n", (unsigned)u);  // 528
  u |= 0xF00Fuwb; printf("%u\n", (unsigned)u); // 0xF21F = 61983
  u &= 0x0FF0uwb; printf("%u\n", (unsigned)u); // 0x0210 = 528
  u ^= 0xFFFFuwb; printf("%u\n", (unsigned)u); // 65007
  return 0;
}
