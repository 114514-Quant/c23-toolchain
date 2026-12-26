// FEATURES: lang.type.bitint lang.type.int-conv lang.expr.cast
// MODE: run
// ORACLE: clang
// Chained casts between _BitInt widths and standard types: each narrowing
// cast to an unsigned _BitInt truncates mod 2^N.
#include <stdio.h>

int main(void) {
  unsigned _BitInt(64) m = 18446744073709551615uwb;
  printf("%u\n", (unsigned)(unsigned _BitInt(13))m);   // 8191
  printf("%u\n", (unsigned)(unsigned _BitInt(8))m);    // 255
  printf("%llu\n", (unsigned long long)m);             // 18446744073709551615
  printf("%u\n", (unsigned)(unsigned _BitInt(16))4294967295uwb); // 65535
  printf("%d\n", (int)(_BitInt(64))(unsigned _BitInt(8))300);    // 44
  printf("%d\n", (int)(_BitInt(32))(unsigned _BitInt(13))8191);  // 8191
  printf("%u\n", (unsigned)(unsigned _BitInt(8))256);    // 0
  return 0;
}
