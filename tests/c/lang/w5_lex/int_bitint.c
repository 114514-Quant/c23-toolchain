// FEATURES: lang.lex.bitint-suffix
// ORACLE: host
#include <stdio.h>
int main(void) {
  unsigned _BitInt(16) x = 5wb;
  x *= 3;
  _BitInt(16) y = -7wb;
  printf("%d\n", (int)x);
  printf("%d\n", (int)y);
  printf("%d\n", 7uwb == 7);
  return 0;
}
