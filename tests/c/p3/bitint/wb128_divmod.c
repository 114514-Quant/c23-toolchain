// FEATURES: lang.expr.div-mod lang.type.bitint
// MODE: run
// ORACLE: clang
// Division and remainder sign semantics on _BitInt(128) (C: trunc toward zero).
#include <stdio.h>
int main(void) {
  _BitInt(128) a = 100000000000000000000000000000000000wb;
  _BitInt(128) b = -7wb;
  printf("%lld %lld\n", (long long)(a / 1000000000000000000wb), (long long)(a % 1000000000000000000wb));
  printf("%lld %lld\n", (long long)((-a) / 7wb), (long long)((-a) % 7wb));
  printf("%lld %lld\n", (long long)(a / (-7wb)), (long long)(a % (-7wb)));
  printf("%lld %lld\n", (long long)((-a) / (-7wb)), (long long)((-a) % (-7wb)));
  unsigned _BitInt(128) u = 0xffffffffffffffffffffffffffffffffuwb;
  unsigned _BitInt(128) q = u / 3u;
  unsigned _BitInt(128) r = u % 3u;
  printf("%llu %llu\n", (unsigned long long)q, (unsigned long long)r);
  return 0;
}
