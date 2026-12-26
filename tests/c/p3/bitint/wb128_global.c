// FEATURES: lang.type.bitint lang.prog.data-structures
// MODE: run
// ORACLE: clang
/* Global and static _BitInt(128) objects with constant initializers. */
#include <stdio.h>
_BitInt(128) g = (_BitInt(128))0xfedcba98765432100123456789abcdefuwb;
static _BitInt(128) s = -1;
const _BitInt(128) k = 1000000000000000000wb;
int main(void) {
  _BitInt(128) loc = g + s;
  static _BitInt(128) sl = 0;
  sl = k * 3;
  printf("%d %d %d\n", (int)(loc == g - 1), (int)(sl == 3000000000000000000wb), (int)(k == 1000000000000000000wb));
  return 0;
}
