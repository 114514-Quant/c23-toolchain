// FEATURES: lang.type.bitint lang.lex.bitint-suffix
// MODE: run
// ORACLE: clang
/* wb / uwb literal suffixes: decimal, hex, negative, out-of-int64 magnitudes. */
#include <stdio.h>
int main(void) {
  _BitInt(128) a = 170141183460469231731687303715884105727wb;  /* 2^127-1 */
  _BitInt(128) b = -170141183460469231731687303715884105727wb - 1; /* -2^127 */
  unsigned _BitInt(128) u = 340282366920938463463374607431768211455uwb; /* 2^128-1 */
  _BitInt(128) h = 0x123456789abcdef0123456789abcdefwb;
  printf("%d %d %d %d\n", (int)(a + 1 == b), (int)(u == 0uwb - 1), (int)(h == 0x123456789abcdef0123456789abcdefwb), (int)(b < a));
  return 0;
}
