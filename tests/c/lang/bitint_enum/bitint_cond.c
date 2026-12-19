// FEATURES: lang.type.bitint lang.expr.conditional lang.expr.assign lang.type.int-conv
// MODE: run
// ORACLE: clang
// Conditional operator and assignment conversions with _BitInt; converting
// an out-of-range value to unsigned _BitInt(N) wraps mod 2^N.
#include <stdio.h>

int main(void) {
  unsigned _BitInt(8) x = 300;      // 300 mod 256 = 44
  printf("%u\n", (unsigned)x);
  _BitInt(32) y = 100;
  printf("%d\n", (int)y);
  int c = 1;
  _BitInt(13) p = -5;
  _BitInt(13) q = 7;
  printf("%d\n", (int)(c ? p : q));   // -5, type stays _BitInt(13)
  printf("%d\n", (int)sizeof(c ? p : q));
  unsigned _BitInt(13) m = 8191;
  printf("%u\n", (unsigned)(c ? m : m)); // 8191
  unsigned _BitInt(13) w = 100000;   // 100000 mod 8192 = 1696
  printf("%u\n", (unsigned)w);
  unsigned _BitInt(16) w2 = -2;      // 65534
  printf("%u\n", (unsigned)w2);
  return 0;
}
