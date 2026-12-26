// FEATURES: lang.type.bitint
// unsigned _BitInt arithmetic is modulo 2^N (6.2.5p13)
#include <stdio.h>
int main(void) {
  unsigned _BitInt(4) u = 15uwb;
  u = u + 1uwb;
  printf("%d\n", (int)u);
  u = 15uwb;
  u = u * u;
  printf("%d\n", (int)u);
  return 0;
}
