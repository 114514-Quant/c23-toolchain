// FEATURES: lang.type.bitint lang.type.uac
// MODE: run
// ORACLE: clang
// _BitInt(65): the smallest wide width; values just beyond 64 bits.
#include <stdio.h>
int main(void) {
  _BitInt(65) a = 0x7fffffffffffffffwb;   /* 2^63-1 */
  _BitInt(65) b = a + 1;                  /* 2^63 */
  _BitInt(65) c = -b;                     /* -2^63 */
  unsigned _BitInt(65) u = 0x1fffffffffffffffuwb + 1;  /* 2^65 wraps to 0 */
  printf("%lld %lld\n", (long long)b, (long long)c);
  printf("%llu\n", (unsigned long long)u);
  return 0;
}
