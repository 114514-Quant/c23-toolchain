// FEATURES: lang.type.bitint lang.type.uac
// MODE: run
// ORACLE: clang
// Usual arithmetic conversions between _BitInt(N) and standard integer types:
// the _BitInt operand converts to the standard type unless it is strictly
// wider (e.g. _BitInt(64) vs int).
#include <stdio.h>

int main(void) {
  _BitInt(13) a = 5;
  _BitInt(32) t = 5;
  _BitInt(64) w = 5;
  unsigned _BitInt(13) u = 7;
  unsigned _BitInt(64) um = 7;
  printf("%d\n", _Generic(a + 1, int: 1, default: 0));       // int
  printf("%d\n", _Generic(t + 1, int: 1, default: 0));       // int
  printf("%d\n", _Generic(w + 1, _BitInt(64): 1, int: 2, default: 0)); // _BitInt(64)
  printf("%d\n", _Generic(u + 1u, unsigned int: 1, default: 0));        // unsigned int
  printf("%d\n", _Generic(w + 1ll, long long: 1, default: 0));         // long long
  printf("%d\n", _Generic(um + 1ull, unsigned long long: 1, default: 0)); // unsigned long long
  // values: mixing with int stays exact (no wrap at the _BitInt width)
  _BitInt(13) big = 4095;
  printf("%d\n", (int)(big + 1));   // 4096
  printf("%d\n", (int)(w + 1));     // 6 as _BitInt(64)
  return 0;
}
