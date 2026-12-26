// FEATURES: lang.type.char-signed
// MODE: run
// 6.2.5p15 - plain char may be signed or unsigned; on this target it is signed
#include <limits.h>
#include <stdio.h>
int main(void) {
  char c = -1;
  printf("%d %d %d\n", c < 0, CHAR_MIN == SCHAR_MIN, CHAR_BIT == 8);
  return (c < 0 && CHAR_BIT == 8) ? 0 : 1;
}
