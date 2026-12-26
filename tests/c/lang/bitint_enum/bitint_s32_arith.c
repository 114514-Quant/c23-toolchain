// FEATURES: lang.type.bitint lang.expr.arith lang.expr.div-mod
// MODE: run
// ORACLE: clang
// signed _BitInt(32) arithmetic (all results in range) and C division
// semantics: quotient truncates toward zero, remainder has the sign of
// the dividend.
#include <stdio.h>

int main(void) {
  _BitInt(32) a = 100000;
  _BitInt(32) b = 200000;
  printf("%d\n", (int)(a + a));      // 200000
  printf("%d\n", (int)(a - b));      // -100000
  _BitInt(32) m = 12345;
  _BitInt(32) k = 6789;
  printf("%d\n", (int)(m * k));       // 83810205
  _BitInt(32) n = -7;
  printf("%d %d\n", (int)(n / 2), (int)(n % 2));   // -3 -1
  printf("%d %d\n", (int)(7 / -2), (int)(7 % -2)); // -3 1
  _BitInt(32) big = 2147483647wb;     // INT_MAX
  printf("%d\n", (int)(big - 1));
  printf("%d\n", (int)(-2147483647wb + big)); // 0
  return 0;
}
