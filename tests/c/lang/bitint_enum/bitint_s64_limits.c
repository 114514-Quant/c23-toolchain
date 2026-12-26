// FEATURES: lang.type.bitint lang.type.int-sizes
// MODE: run
// ORACLE: clang
// signed _BitInt(64) covers the full 64-bit signed range; arithmetic stays
// in range (no signed overflow).
#include <stdio.h>

int main(void) {
  _BitInt(64) min = -9223372036854775807wb - 1;  // -2^63
  _BitInt(64) max = 9223372036854775807wb;       // 2^63-1
  printf("%lld\n", (long long)min);
  printf("%lld\n", (long long)max);
  printf("%lld\n", (long long)(min + 1));
  printf("%lld\n", (long long)(max - 1));
  printf("%lld\n", (long long)(min / 3));   // truncates toward zero
  printf("%lld\n", (long long)(min % 7));    // sign follows dividend
  printf("%lld\n", (long long)(min / 2));
  printf("%d\n", min < max);
  return 0;
}
