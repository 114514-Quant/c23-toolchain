// FEATURES: lang.std.c23-mode lang.lex.bitint-suffix
// ORACLE: none (gcc 13 has no _BitInt/wb suffix support, expected output is from the C23 standard)
// C23: bit-precise integer suffixes wb/uwb
#include <stdio.h>
int main(void) {
  _BitInt(32) a = 1wb;
  unsigned _BitInt(32) b = 2uwb;
  printf("%d %d\n", (int)a, (int)b);
  printf("%d\n", (int)(a + b));
  return 0;
}
