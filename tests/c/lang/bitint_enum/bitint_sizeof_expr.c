// FEATURES: lang.type.bitint lang.expr.sizeof lang.type.uac
// MODE: run
// ORACLE: clang
// sizeof of _BitInt expressions: _BitInt-only expressions keep the narrow
// type (no promotion), while mixing with int converts to int.
#include <stdio.h>

int main(void) {
  _BitInt(13) a = 5;
  printf("%d %d %d\n", (int)sizeof(a + a), (int)sizeof(+a), (int)sizeof(-a));
  printf("%d %d\n", (int)sizeof(a << 1), (int)sizeof(a >> 1));
  printf("%d\n", (int)sizeof(1 ? a : a));
  printf("%d %d\n", (int)sizeof(a + 1), (int)sizeof(a * 1));  // int
  printf("%d\n", (int)sizeof(a == 1));
  unsigned _BitInt(64) m = 1;
  printf("%d %d\n", (int)sizeof(m + m), (int)sizeof(m + 1ull)); // 8 8
  return 0;
}
