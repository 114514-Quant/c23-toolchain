// FEATURES: lang.expr.arith lang.type.unsigned-wrap
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%lld\n", 3000000000LL * 3);
  printf("%lld\n", -9000000000LL / 3);
  printf("%lld\n", -9000000001LL % 3);
  printf("%llu\n", 18446744073709551615ULL / 3ULL);
  printf("%llu\n", 18446744073709551615ULL % 7ULL);
  unsigned u = 1000000000u;
  printf("%u\n", u * 3u);
  printf("%u\n", u * 5u); /* wraps modulo 2^32 */
  return 0;
}
