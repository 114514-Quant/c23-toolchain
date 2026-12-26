// FEATURES: lang.type.bitint lang.expr.arith
// MODE: run
// ORACLE: clang
/* Extreme values of _BitInt(128) and unsigned wraparound. */
#include <stdio.h>
int main(void) {
  _BitInt(128) max = 0x7fffffffffffffffffffffffffffffffwb;
  _BitInt(128) min = -max - 1;
  unsigned _BitInt(128) umax = 0xffffffffffffffffffffffffffffffffuwb;
  unsigned _BitInt(128) u1 = umax + 1;      /* wraps to 0 */
  unsigned _BitInt(128) u2 = (unsigned _BitInt(128))0 - 1;  /* back to umax */
  printf("%d %d %d\n", (int)(min < max), (int)(-max == min + 1), (int)(u1 == 0uwb));
  printf("%d %d\n", (int)(u2 == umax), (int)(max + min == -1));
  return 0;
}
