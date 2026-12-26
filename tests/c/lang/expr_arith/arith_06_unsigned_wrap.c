// FEATURES: lang.expr.arith lang.type.unsigned-wrap
// ORACLE: any
#include <stdio.h>
int main(void) {
  unsigned u = 4294967295u;
  printf("%u\n", u + 1u);
  printf("%u\n", (u + 2u) - 3u);
  unsigned long long ull = 18446744073709551615ULL;
  printf("%llu\n", ull + 1ULL);
  printf("%u\n", 0u - 1u);
  return 0;
}
