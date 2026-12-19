// FEATURES: lang.expr.bitwise lang.expr.shift
// ORACLE: xor swap and bit flags
#include <stdio.h>
static unsigned popcount(unsigned v) {
  unsigned c = 0;
  while (v) { c += v & 1u; v >>= 1; }
  return c;
}
int main(void) {
  printf("%u\n", popcount(0u));
  printf("%u\n", popcount(0xFFu));
  printf("%u\n", popcount(0xF0F0u));
  int x = 3, y = 9;
  x ^= y; y ^= x; x ^= y;
  printf("%d %d\n", x, y);
  unsigned flags = 0u;
  flags |= 1u << 3;
  printf("%u\n", flags);
  flags &= ~(1u << 3);
  printf("%u\n", flags);
  return 0;
}
