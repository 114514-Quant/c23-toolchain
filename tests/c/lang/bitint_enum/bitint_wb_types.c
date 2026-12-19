// FEATURES: lang.lex.bitint-suffix lang.type.bitint lang.type.promotion
// MODE: run
// ORACLE: clang
// wb/uwb literal width selection: the width W is the smallest that can
// represent the value (W >= 2 for wb, W >= 1 for uwb). _BitInt does not
// undergo integer promotion, so sizeof of a narrow _BitInt stays 1.
#include <stdio.h>

int main(void) {
  // signed wb: smallest signed width >= 2 that fits
  _Static_assert(_Generic(0wb, _BitInt(2): 1, default: 0), "0wb is _BitInt(2)");
  _Static_assert(_Generic(1wb, _BitInt(2): 1, default: 0), "1wb is _BitInt(2)");
  _Static_assert(_Generic(-1wb, _BitInt(2): 1, default: 0), "-1wb is _BitInt(2)");
  _Static_assert(_Generic(2wb, _BitInt(3): 1, default: 0), "2wb is _BitInt(3)");
  _Static_assert(_Generic(3wb, _BitInt(3): 1, default: 0), "3wb is _BitInt(3)");
  _Static_assert(_Generic(127wb, _BitInt(8): 1, default: 0), "127wb is _BitInt(8)");
  _Static_assert(_Generic(128wb, _BitInt(9): 1, default: 0), "128wb is _BitInt(9)");
  _Static_assert(_Generic(255wb, _BitInt(9): 1, default: 0), "255wb is _BitInt(9)");
  _Static_assert(_Generic(256wb, _BitInt(10): 1, default: 0), "256wb is _BitInt(10)");
  _Static_assert(_Generic(32767wb, _BitInt(16): 1, default: 0), "32767wb is _BitInt(16)");
  _Static_assert(_Generic(32768wb, _BitInt(17): 1, default: 0), "32768wb is _BitInt(17)");
  _Static_assert(_Generic(2147483647wb, _BitInt(32): 1, default: 0), "INT_MAX wb is _BitInt(32)");
  _Static_assert(_Generic(2147483648wb, _BitInt(33): 1, default: 0), "2^31 wb is _BitInt(33)");
  _Static_assert(_Generic(9223372036854775807wb, _BitInt(64): 1, default: 0), "max wb is _BitInt(64)");
  // unsigned uwb: smallest unsigned width >= 1 that fits
  _Static_assert(_Generic(1uwb, unsigned _BitInt(1): 1, default: 0), "1uwb is unsigned _BitInt(1)");
  _Static_assert(_Generic(2uwb, unsigned _BitInt(2): 1, default: 0), "2uwb is unsigned _BitInt(2)");
  _Static_assert(_Generic(3uwb, unsigned _BitInt(2): 1, default: 0), "3uwb is unsigned _BitInt(2)");
  _Static_assert(_Generic(255uwb, unsigned _BitInt(8): 1, default: 0), "255uwb is unsigned _BitInt(8)");
  _Static_assert(_Generic(256uwb, unsigned _BitInt(9): 1, default: 0), "256uwb is unsigned _BitInt(9)");
  _Static_assert(_Generic(65535uwb, unsigned _BitInt(16): 1, default: 0), "65535uwb is unsigned _BitInt(16)");
  _Static_assert(_Generic(4294967295uwb, unsigned _BitInt(32): 1, default: 0), "4294967295uwb is unsigned _BitInt(32)");
  _Static_assert(_Generic(4294967296uwb, unsigned _BitInt(33): 1, default: 0), "2^32 uwb is unsigned _BitInt(33)");
  _Static_assert(_Generic(18446744073709551615uwb, unsigned _BitInt(64): 1, default: 0), "max uwb is unsigned _BitInt(64)");

  printf("ok %d %d %d\n", (int)sizeof(0wb), (int)sizeof(127wb), (int)sizeof(128wb));
  printf("%d %d\n", (int)sizeof(1uwb), (int)sizeof(255uwb));
  return 0;
}
