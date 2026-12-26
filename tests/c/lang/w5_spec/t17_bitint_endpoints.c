// FEATURES: lang.type.bitint
// endpoints of the ranges of signed/unsigned _BitInt
#include <stdio.h>
int main(void) {
  unsigned _BitInt(8) u = 255uwb;
  printf("%d\n", (int)u);
  signed _BitInt(8) s = -128wb;
  printf("%d\n", (int)s);
  s = 127wb;
  printf("%d\n", (int)s);
  return 0;
}
