// FEATURES: lang.type.bitint lang.type.uac
// MODE: run
// ORACLE: clang
// Mixing two _BitInt widths of the same signedness: the narrower operand
// converts to the wider type.
#include <stdio.h>

int main(void) {
  _BitInt(13) a = 4095;
  _BitInt(20) b = 500000;
  printf("%d\n", _Generic(a + b, _BitInt(20): 1, default: 0));
  printf("%d\n", (int)(a + b));   // 504095
  unsigned _BitInt(13) u = 8191;
  unsigned _BitInt(20) v = 1000000;
  printf("%d\n", _Generic(u + v, unsigned _BitInt(20): 1, default: 0));
  printf("%u\n", (unsigned)(u + v));  // 1008191
  _BitInt(33) c = 4294967295wb;
  _BitInt(64) d = 1;
  printf("%d\n", _Generic(c + d, _BitInt(64): 1, default: 0));
  printf("%lld\n", (long long)(c + d));  // 4294967296
  return 0;
}
