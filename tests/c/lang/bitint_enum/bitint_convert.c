// FEATURES: lang.type.bitint lang.type.int-conv lang.expr.cast
// MODE: run
// ORACLE: clang
// Conversions between _BitInt widths and standard integer types: converting
// to unsigned _BitInt(N) wraps mod 2^N; in-range signed conversions are exact.
#include <stdio.h>

int main(void) {
  printf("%u\n", (unsigned)(unsigned _BitInt(13))100000);  // 1696
  printf("%u\n", (unsigned)(unsigned _BitInt(8))-1);      // 255
  printf("%u\n", (unsigned)(unsigned _BitInt(8))300);     // 44
  printf("%u\n", (unsigned)(unsigned _BitInt(16))-2);     // 65534
  printf("%d\n", (int)(_BitInt(32))-2000000000wb);        // -2000000000
  printf("%llu\n", (unsigned long long)((unsigned _BitInt(64))0 - 2)); // 2^64-2
  printf("%lld\n", (long long)(_BitInt(64))-5000000000wb); // -5000000000
  printf("%u\n", (unsigned)(unsigned _BitInt(13))-1);     // 8191
  printf("%u %u %u\n", (unsigned)(unsigned _BitInt(1))1,
         (unsigned)(unsigned _BitInt(1))2, (unsigned)(unsigned _BitInt(1))3); // 1 0 1
  return 0;
}
