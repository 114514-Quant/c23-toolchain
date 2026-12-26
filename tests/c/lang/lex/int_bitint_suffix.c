// FEATURES: lang.lex.bitint-suffix
// ORACLE: any
#include <stdio.h>
int main(void) {
  _BitInt(32) a = 1wb;
  unsigned _BitInt(32) b = 1uwb;
  _BitInt(64) c = 0wb;
  _BitInt(12) d = 100wb;
  printf("%d %d %d %d\n", (int)a, (int)b, (int)c, (int)d);
  printf("%d %d\n", (int)(a + 1), (int)(b * 3));
  return 0;
}
