// FEATURES: lang.type.bitint lang.type.bool lang.stmt.if
// MODE: run
// ORACLE: clang
// _BitInt values used as conditions and converted to bool: zero is false,
// anything else is true.
#include <stdbool.h>
#include <stdio.h>

int main(void) {
  unsigned _BitInt(8) x = 255;
  _BitInt(13) z = 0;
  if (x) printf("x-true\n"); else printf("x-false\n");
  if (!z) printf("z-zero\n"); else printf("z-nz\n");
  printf("%d %d\n", z ? 1 : 0, x ? 1 : 0);
  bool b = x;
  bool c = z;
  printf("%d %d\n", (int)b, (int)c);
  unsigned _BitInt(1) one = 1uwb;
  printf("%d\n", one ? 10 : 20);   // 10
  printf("%d\n", !one);            // 0
  return 0;
}
