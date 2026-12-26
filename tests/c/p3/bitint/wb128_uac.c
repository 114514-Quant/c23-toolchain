// FEATURES: lang.type.bitint lang.type.uac
// MODE: run
// ORACLE: clang
/* Usual arithmetic conversions between wide _BitInt widths and signedness. */
#include <stdio.h>
int main(void) {
  _BitInt(96) a = -5;
  _BitInt(128) b = 3;
  _BitInt(128) c = a + b;          /* converts to _BitInt(128) */
  unsigned _BitInt(96) u = 1;
  _BitInt(96) d = a + u;           /* same width: signed+unsigned -> unsigned */
  unsigned _BitInt(96) e = (unsigned _BitInt(96))(a + u);
  printf("%lld %d %u\n", (long long)c, (int)(d == 0uwb - 4), (unsigned)e);
  printf("%d %d\n", (int)(a < b), (int)(u > a));
  return 0;
}
