// FEATURES: lang.type.bitint lang.type.promotion lang.type.unsigned-wrap lang.expr.incdec
// MODE: run
// ORACLE: clang
// _BitInt does not undergo integer promotion: ++/--/compound assignment and
// shifts keep the _BitInt type and wrap mod 2^13 for unsigned _BitInt(13).
#include <stdio.h>

int main(void) {
  unsigned _BitInt(13) u = 8191;   // max is 2^13-1
  printf("%u\n", (unsigned)u++);    // prints 8191, then wraps to 0
  printf("%u\n", (unsigned)u);
  u = 0;
  printf("%u\n", (unsigned)u--);    // prints 0, then wraps to 8191
  printf("%u\n", (unsigned)u);
  u = 8191;
  u += 1uwb;
  printf("%u\n", (unsigned)u);      // 0
  u = 0;
  u -= 1uwb;
  printf("%u\n", (unsigned)u);      // 8191
  // shift keeps the _BitInt(13) type (no promotion to int)
  _Static_assert(_Generic(u << 1, unsigned _BitInt(13): 1, default: 0), "shift stays _BitInt(13)");
  printf("%d %d\n", (int)sizeof(u << 1), (int)sizeof(+u));
  u = 8191;
  printf("%u\n", (unsigned)(u << 1)); // 16382 mod 8192 = 8190
  printf("%u\n", (unsigned)(u >> 1)); // 4095
  return 0;
}
