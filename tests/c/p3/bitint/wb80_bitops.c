// FEATURES: lang.type.bitint lang.expr.bitwise
// MODE: run
// ORACLE: clang
// Bitwise operators on unsigned _BitInt(80) (a non-power-of-two, non-64-multiple width).
#include <stdio.h>
int main(void) {
  unsigned _BitInt(80) a = 0x123456789abcdef01234uwb;
  unsigned _BitInt(80) b = 0x0fedcba9876543210fedcuwb;
  unsigned _BitInt(80) x = a & b;
  unsigned _BitInt(80) o = a | b;
  unsigned _BitInt(80) r = a ^ b;
  unsigned _BitInt(80) n = ~a;
  printf("%llx %llx\n", (unsigned long long)(x & 0xffffffffffffffffu), (unsigned long long)(o >> 64));
  printf("%llx %llx\n", (unsigned long long)(r & 0xffffffffffffffffu), (unsigned long long)(n >> 64));
  return 0;
}
