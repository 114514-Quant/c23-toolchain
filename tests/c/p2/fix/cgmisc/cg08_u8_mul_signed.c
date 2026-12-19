// cg08: signed _BitInt(8) multiplication keeps 8-bit wrap-around semantics
// (the low 8 bits of the product), for register and immediate operands, and
// never emits the non-existent `imulb` form.
// CHECKED AGAINST: gcc 13 (same program, same output).
// FEATURES: lang.type.bitint lang.expr.arith
// MODE: run
#include <stdio.h>
int main(void) {
  _BitInt(8) a = -3;
  _BitInt(8) b = 5;
  _BitInt(8) big = 100;
  printf("%d\n", (int)(a * b));        /* -15 */
  printf("%d\n", (int)(a * a));        /* 9 */
  printf("%d\n", (int)(big * big));    /* 10000 mod 256 = 10000-39*256=16 */
  printf("%d\n", (int)(big * 3));      /* 300 mod 256 = 44 */
  printf("%d\n", (int)(-8 * 3));       /* -24 */
  return 0;
}
