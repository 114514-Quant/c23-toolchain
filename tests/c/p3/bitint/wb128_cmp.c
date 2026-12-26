// FEATURES: lang.type.bitint lang.expr.relational lang.expr.equality
// MODE: run
// ORACLE: clang
// Relational and equality operators on _BitInt(128), signed and unsigned.
#include <stdio.h>
int main(void) {
  _BitInt(128) a = -1;
  _BitInt(128) b = 1;
  unsigned _BitInt(128) u = 0xffffffffffffffffffffffffffffffffuwb;
  unsigned _BitInt(128) v = 1;
  printf("%d %d %d %d\n", a < b, a > b, a == -1, a != b);
  printf("%d %d %d\n", u > v, u == v, u < v);
  printf("%d %d\n", (int)(a == (unsigned _BitInt(128))0xffffffffffffffffuwb), (int)(u == 0xffffffffffffffffffffffffffffffffuwb));
  return 0;
}
