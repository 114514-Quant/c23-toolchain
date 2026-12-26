// FEATURES: lang.type.bitint
// unsigned _BitInt(8): 0..255, wraparound on overflow
#include <stdio.h>
int main(void) {
  unsigned _BitInt(8) u = 200uwb;
  u = u + 100uwb;
  printf("%d\n", (int)u);
  u = 255uwb;
  printf("%d\n", (int)u);
  u = u + 1uwb;
  printf("%d\n", (int)u);
  return 0;
}
